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
#include "mi_ai_common.h"
#include "mi_ai_datatype.h"
#include "mi_ai_impl.h"
#include "mi_ai_impl_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_module_define.h"


#define AI_MAX_DEV_NUM      1
#define AI_DEV_STATUS_NUM   (MI_AUDIO_PASSTHROUGH_DEV_2 + 1)
#define AI_MAX_CHNGRP_NUM   8
#define AI_MAX_IF_SLOT      4
#define AI_CHN_PER_IF       2
#define AI_ECHO_CHN_NUM     2
#define AI_MAX_I2S_RX_NUM   1
#define AI_I2S_SET_NUM      4
#define AI_ECHO_LOCK_IDX    8
#define AI_FILE_PATH_LEN    128
#define AI_FILE_OPEN_FLAGS  (CAM_FS_O_RDWR | CAM_FS_O_CREAT | CAM_FS_O_TRUNC)
#define AI_MIN_DPGA_GAIN    (-127)
#define AI_MAX_DPGA_GAIN    128
#define AI_MAX_AMIC_IF_GAIN 21
#define AI_MAX_DMIC_IF_GAIN 6

#define AI_IS_PASSTHROUGH_DEV(dev) ((dev) >= MI_AUDIO_PASSTHROUGH_DEV_1 && (dev) <= MI_AUDIO_PASSTHROUGH_DEV_2)
#define AI_IS_ATTACHED(status)     ((status) == E_MI_AI_STATUS_ATTACHED || (status) == E_MI_AI_STATUS_STARTED)

#define AI_CHECK_DEV(line, dev)                                                                                      \
    do                                                                                                               \
    {                                                                                                                \
        if ((dev) >= AI_MAX_DEV_NUM && !AI_IS_PASSTHROUGH_DEV(dev))                                                  \
        {                                                                                                            \
            DBG_ERR(line, "[%s:%d] invalid device id[%d], support device id[0, %d].\n", __func__, line, \
                    dev, AI_MAX_DEV_NUM - 1);                                                                        \
            return MI_AI_ERR_INVALID_DEVID;                                                                          \
        }                                                                                                            \
    } while (0)

#define AI_CHECK_PTR(line, ptr)                                                      \
    do                                                                               \
    {                                                                                \
        if ((ptr) == NULL)                                                           \
        {                                                                            \
            DBG_ERR(line, "[%s:%d] null pointer.\n", __func__, line);  \
            return MI_AI_ERR_NULL_PTR;                                               \
        }                                                                            \
    } while (0)

#define AI_CHECK_IF(line, aiIf)                                                                      \
    do                                                                                               \
    {                                                                                                \
        if ((aiIf) <= E_MI_AI_IF_NONE || (aiIf) >= E_MI_AI_IF_MAX)                                        \
        {                                                                                            \
            DBG_ERR(line, "[%s:%d] invalid interface[%d].\n", __func__, line, aiIf);   \
            return MI_AI_ERR_ILLEGAL_PARAM;                                                          \
        }                                                                                            \
    } while (0)

#define AI_CHECK_I2S_IF(aiIf)                                                                            \
    do                                                                                                   \
    {                                                                                                    \
        MI_S32 _s32I2sSet;                                                                               \
        if ((aiIf) < E_MI_AI_IF_I2S_A_01 || (aiIf) > E_MI_AI_IF_I2S_D_ef)                                \
        {                                                                                                \
            return MI_AI_ERR_ILLEGAL_PARAM;                                                              \
        }                                                                                                \
        _s32I2sSet = MI_AI_COMMON_I2sIfToI2sSet(aiIf);                                                     \
        if (_s32I2sSet == -1 || _s32I2sSet >= AI_MAX_I2S_RX_NUM)                                         \
        {                                                                                                \
            return MI_AI_ERR_ILLEGAL_PARAM;                                                              \
        }                                                                                                \
    } while (0)

#define AI_CHECK_CHNGRP(line, dev, grp)                                                                               \
    do                                                                                                                \
    {                                                                                                                 \
        _MI_AI_DevImplStatus_t *_pTmpDevImplStatus = &g_pImplStatus[dev];                                             \
        if ((grp) >= _pTmpDevImplStatus->u8ChnGrpCnt)                                                                 \
        {                                                                                                             \
            DBG_ERR(line, "[%s:%d] invalid channel group id[%d], support device id[0, %d].\n", __func__, \
                    line, grp, _pTmpDevImplStatus->u8ChnGrpCnt - 1);                                                  \
            return MI_AI_ERR_INVALID_CHNGRPID;                                                                        \
        }                                                                                                             \
    } while (0)

#define AI_CHECK_CHNGRP_OR_ECHO(line, dev, grp)                                                          \
    do                                                                                                   \
    {                                                                                                    \
        _MI_AI_DevImplStatus_t *_pTmpDevImplStatus = &g_pImplStatus[dev];                                \
        if ((grp) >= _pTmpDevImplStatus->u8ChnGrpCnt && (grp) != MI_AI_ECHO_CHN_GROUP_ID)                \
        {                                                                                                \
            DBG_ERR(line, "[%s:%d] invalid channel group id[%d], support device id[0, %d] or [%d].\n",   \
                    __func__, line, grp, _pTmpDevImplStatus->u8ChnGrpCnt - 1,              \
                    MI_AI_ECHO_CHN_GROUP_ID);                                                            \
            return MI_AI_ERR_INVALID_CHNGRPID;                                                           \
        }                                                                                                \
    } while (0)

#define AI_CHECK_FORMAT(line, val)                                                                 \
    do                                                                                             \
    {                                                                                              \
        if ((val) != E_MI_AUDIO_FORMAT_PCM_S16_LE && (val) != E_MI_AUDIO_FORMAT_PCM_S24_LE         \
            && (val) != E_MI_AUDIO_FORMAT_PCM_S32_LE)                                              \
        {                                                                                          \
            DBG_ERR(line, "[%s:%d] invalid format[%d].\n", __func__, line, val);     \
            return MI_AI_ERR_ILLEGAL_PARAM;                                                        \
        }                                                                                          \
    } while (0)

#define AI_CHECK_SOUND_MODE(line, val)                                                               \
    do                                                                                               \
    {                                                                                                \
        if ((val) != E_MI_AUDIO_SOUND_MODE_MONO && (val) != E_MI_AUDIO_SOUND_MODE_STEREO             \
            && (val) != E_MI_AUDIO_SOUND_MODE_4CH && (val) != E_MI_AUDIO_SOUND_MODE_6CH              \
            && (val) != E_MI_AUDIO_SOUND_MODE_8CH)                                                   \
        {                                                                                            \
            DBG_ERR(line, "[%s:%d] invalid sound mode[%d].\n", __func__, line, val);   \
            return MI_AI_ERR_ILLEGAL_PARAM;                                                          \
        }                                                                                            \
    } while (0)

#define AI_CHECK_SAMPLE_RATE(line, val)                                                            \
    do                                                                                             \
    {                                                                                              \
        if ((val) != E_MI_AUDIO_SAMPLE_RATE_8000 && (val) != E_MI_AUDIO_SAMPLE_RATE_16000          \
            && (val) != E_MI_AUDIO_SAMPLE_RATE_32000 && (val) != E_MI_AUDIO_SAMPLE_RATE_48000)     \
        {                                                                                          \
            DBG_ERR(line, "[%s:%d] invalid sample rate[%d], only support 8/16/32/48K.\n",          \
                    __func__, line, val);                                            \
            return MI_AI_ERR_ILLEGAL_PARAM;                                                        \
        }                                                                                          \
    } while (0)

#define AI_CHECK_I2S_MODE(line, val)                                                                                 \
    do                                                                                                               \
    {                                                                                                                \
        if ((val) > E_MI_AUDIO_I2S_MODE_TDM_SLAVE)                                                                   \
        {                                                                                                            \
            DBG_ERR(line,                                                                                            \
                    "[%s:%d] invalid I2s format enum value[%d], only supports "                                      \
                    "i2s-master/i2s-slave/tdm-master/tdm-slave mode.\n",                                             \
                    __func__, line, val);                                                              \
            return MI_AI_ERR_ILLEGAL_PARAM;                                                                          \
        }                                                                                                            \
    } while (0)

#define AI_CHECK_I2S_SLOTS(line, cfg)                                                                       \
    do                                                                                                      \
    {                                                                                                       \
        if ((cfg)->enMode >= E_MI_AUDIO_I2S_MODE_TDM_MASTER && (cfg)->u32TdmSlots != 1)                     \
        {                                                                                                   \
            DBG_ERR(line, "MI AO I2S TX tdm mode only supports 1 slots.\n");                                \
            return MI_AI_ERR_ILLEGAL_PARAM;                                                                 \
        }                                                                                                   \
    } while (0)

#define AI_CHECK_I2S_FORMAT(line, val)                                                                               \
    do                                                                                                               \
    {                                                                                                                \
        if ((val) > E_MI_AUDIO_I2S_FMT_LEFT_JUSTIFY_MSB)                                                             \
        {                                                                                                            \
            DBG_ERR(line, "[%s:%d] invalid I2s format enum value[%d], only support I2S-MSB/LEFT-JUSTIFY-MSB.\n",     \
                    __func__, line, val);                                                              \
            return MI_AI_ERR_ILLEGAL_PARAM;                                                                          \
        }                                                                                                            \
    } while (0)

#define AI_CHECK_I2S_BITWIDTH(line, val)                                                                 \
    do                                                                                                   \
    {                                                                                                    \
        if ((val) != E_MI_AUDIO_BIT_WIDTH_16)                                                            \
        {                                                                                                \
            DBG_ERR(line, "[%s:%d] invalid I2s bit width enum value[%d], only support 16bit.\n",         \
                    __func__, line, val);                                                  \
            return MI_AI_ERR_ILLEGAL_PARAM;                                                              \
        }                                                                                                \
    } while (0)

#define AI_CHECK_I2S_MCLK(line, val)                                                                        \
    do                                                                                                      \
    {                                                                                                       \
        if ((val) >= E_MI_AUDIO_I2S_MCLK_22_5792M)                                                          \
        {                                                                                                   \
            DBG_ERR(line, "[%s:%d] invalid I2s mclk enum value[%d].\n", __func__, line, val); \
            return MI_AI_ERR_ILLEGAL_PARAM;                                                                 \
        }                                                                                                   \
    } while (0)

#define AI_CHECK_RANGE(line, ptr, base, size) \
    MI_BUG_ON(line, (void *)(ptr) < (void *)(base)); \
    MI_BUG_ON(line, (void *)(ptr) >= (void *)((MI_U8 *)(base) + (size)))


CamProcEntry_t *MI_DEVICE_GetSelfDir_ai(void);

static MI_AI_If_e g_enDev0SupportIfs[]            = {E_MI_AI_IF_ADC_AB, E_MI_AI_IF_DMIC_A_01, E_MI_AI_IF_I2S_A_01, E_MI_AI_IF_ECHO_A};
static MI_AI_If_e g_enPassthroughDev1SupportIfs[] = {E_MI_AI_IF_ADC_AB, E_MI_AI_IF_DMIC_A_01};

char *g_aIfMapToStr[E_MI_AI_IF_MAX + 1] = {
    "NONE",     "ADC_AB",   "ADC_CD",   "DMIC_A_01", "DMIC_A_23", "I2S_A_01", "I2S_A_23", "I2S_A_45", "I2S_A_67",
    "I2S_A_89", "I2S_A_ab", "I2S_A_cd", "I2S_A_ef",  "I2S_B_01",  "I2S_B_23", "I2S_B_45", "I2S_B_67", "I2S_B_89",
    "I2S_B_ab", "I2S_B_cd", "I2S_B_ef", "I2S_C_01",  "I2S_C_23",  "I2S_C_45", "I2S_C_67", "I2S_C_89", "I2S_C_ab",
    "I2S_C_cd", "I2S_C_ef", "I2S_D_01", "I2S_D_23",  "I2S_D_45",  "I2S_D_67", "I2S_D_89", "I2S_D_ab", "I2S_D_cd",
    "I2S_D_ef", "ECHO",     "HDMI",     "DMIC_A_45", "DMIC_A_67", "SPDIF_A",
    "NONE",
};

MHAL_AI_IF_e g_aMiIfMapToMhalIf[E_MI_AI_IF_MAX + 1] = {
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
    E_MHAL_AI_IF_DMIC_A_4_5,     E_MHAL_AI_IF_DMIC_A_6_7,     E_MHAL_AI_IF_SPDIF_RX_A_0_1,
    E_MHAL_AI_IF_NONE,
};

static int              g_dmaBufferSize;
static int              g_threadPriority = 98;
static MI_BOOL          g_bUsedDmaInterrupt = TRUE;
static _MI_AI_ModInfo_t g_stModInfo;
static MI_U32           g_u32ArraySize;
static MI_U32           g_triggerIntervalMs[AI_MAX_DEV_NUM];

static _MI_AI_DevImplStatus_t *g_pImplStatus;
static _MI_AI_IMPL_IfInfo_t    g_aIfInfo[E_MI_AI_IF_MAX + 1];
static _MI_AUDIO_I2sInfo_t     g_aI2sRxConfig[AI_I2S_SET_NUM];
static MI_U8                   g_au8I2sRxRefCnt[AI_I2S_SET_NUM];

_MI_AI_ModRefOpsParam_t *gp_stMiAiModRefDbgOpsParam;

static MI_U32 _MI_AI_IMPL_FormatToBytes(MI_AUDIO_Format_e enFormat)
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
            MI_BUG_ON(87, TRUE);
            return 2;
    }
}

static void _MI_AI_IMPL_CheckDevXrun(MI_U32 u16DevId)
{
    MHAL_AI_Dma_e enAiDma;

    if (AI_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return;
    }
    if (g_pImplStatus[u16DevId].eDevStatus != E_MI_AI_STATUS_STARTED)
    {
        return;
    }
    enAiDma = MI_AI_COMMON_MiDevToMhalDev(u16DevId);
    DBG_INFO(115, "MHAL_AUDIO_AI_IsXrun enAiDma[%d].\n", enAiDma);
    if (MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_IsXrun(enAiDma))
    {
        DBG_INFO(118, "MHAL_AUDIO_AI_Start enAiDma[%d].\n", enAiDma);
        if (MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_Start(enAiDma) != MI_SUCCESS)
        {
            DBG_ERR(122, "enAiDma[%d] MHAL_AUDIO_AI_Start failed.\n", enAiDma);
        }
        DBG_WRN(124, "MI AI device%d XRUN!!!\n", u16DevId);
    }
}

static MI_U16 _MI_AI_IMPL_GetDevFromDevImplStatus(const _MI_AI_DevImplStatus_t *const pDevImplStatus)
{
    MI_U16 u16DevId;

    for (u16DevId = 0; u16DevId < AI_DEV_STATUS_NUM; u16DevId++)
    {
        if (pDevImplStatus == &g_pImplStatus[u16DevId])
        {
            return u16DevId;
        }
    }
    MI_SYS_PROC_BugOn(152);
    return 0;
}

static MHAL_AUDIO_I2sMode_e _MI_AI_IMPL_MiI2sModeToMhalI2sMode(MI_AUDIO_I2sMode_e enMode)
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

static MI_S32 _MI_AI_IMPL_MhalAdjustSampleRate(MI_U16 u16DevId, MI_S32 s32SampleRateOffset, MI_U8 u8PowerThr)
{
    MHAL_AI_Dma_e enMhalAiDma = MI_AI_COMMON_MiDevToMhalDev(u16DevId);

    return MHAL_AUDIO_GetInternalApi()->pMhal_AUDIO_Ai_Adjust_Rate(enMhalAiDma, s32SampleRateOffset, u8PowerThr);
}

static MHAL_AUDIO_BitWidth_e _MI_AI_IMPL_MiI2sBitWidthToMhalI2sBitWidth(MI_AUDIO_I2sBitWidth_e enBitWidth)
{
    switch (enBitWidth)
    {
        case E_MI_AUDIO_BIT_WIDTH_16:
            return E_MHAL_AUDIO_BITWIDTH_16;
        default:
            return (MHAL_AUDIO_BitWidth_e)-1;
    }
}

static MHAL_AUDIO_BitWidth_e _MI_AI_IMPL_MiFormatToMhalBitWidth(MI_AUDIO_Format_e enFormat)
{
    switch (enFormat)
    {
        case E_MI_AUDIO_FORMAT_PCM_S16_LE:
            return E_MHAL_AUDIO_BITWIDTH_16;
        default:
            return (MHAL_AUDIO_BitWidth_e)-1;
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
            return (MHAL_AUDIO_I2sFmt_e)-1;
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
            return (MHAL_AUDIO_Rate_e)-1;
    }
}

static MHAL_AUDIO_I2sMck_e _MI_AI_IMPL_MiI2sMclkToMhalI2sMclk(MI_AUDIO_I2sMclk_e enMclk)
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

static MI_S32 _MI_AI_IMPL_UpdateIfStatus(MI_AI_If_e enAiIf, _MI_AI_IMPL_IfStatus_e eIfStatus, MI_BOOL bSetIfAlone)
{
    MI_U8 u8StartIf;
    MI_U8 u8EndIf;

    switch (enAiIf)
    {
        case E_MI_AI_IF_I2S_A_01 ... E_MI_AI_IF_I2S_A_ef:
            u8StartIf = E_MI_AI_IF_I2S_A_01;
            u8EndIf   = E_MI_AI_IF_I2S_A_ef;
            break;
        case E_MI_AI_IF_I2S_B_01 ... E_MI_AI_IF_I2S_B_ef:
            u8StartIf = E_MI_AI_IF_I2S_B_01;
            u8EndIf   = E_MI_AI_IF_I2S_B_ef;
            break;
        case E_MI_AI_IF_I2S_C_01 ... E_MI_AI_IF_I2S_C_ef:
            u8StartIf = E_MI_AI_IF_I2S_C_01;
            u8EndIf   = E_MI_AI_IF_I2S_C_ef;
            break;
        case E_MI_AI_IF_I2S_D_01 ... E_MI_AI_IF_I2S_D_ef:
            u8StartIf = E_MI_AI_IF_I2S_D_01;
            u8EndIf   = E_MI_AI_IF_I2S_D_ef;
            break;
        default:
            DBG_ERR(393, "This interface[%d] is not support !\n", enAiIf);
            return MI_AI_ERR_NOT_SUPPORT;
    }
    for (; u8StartIf <= u8EndIf; u8StartIf++)
    {
        g_aIfInfo[u8StartIf].eIfStatus = eIfStatus;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_UpdateIfAttachStatus(MI_U16 u16DevId, MI_AI_If_e *aenAiIfs, MI_U8 u8AiIfSize, MI_BOOL bAttached)
{
    MI_U8 i;

    AI_CHECK_PTR(409, aenAiIfs);
    for (i = 0; i < u8AiIfSize; i++)
    {
        if (bAttached)
        {
            g_aIfInfo[aenAiIfs[i]].u32AttachMap |= 1 << u16DevId;
        }
        else
        {
            g_aIfInfo[aenAiIfs[i]].u32AttachMap &= ~(1 << u16DevId);
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_OpenAllDumpMhalChnFile(_MI_AI_DevImplStatus_t *const pDevImplStatus, const char *const dumpPath)
{
    MI_U16 u16DevId;
    MI_U8  i;
    char   szFile[AI_FILE_PATH_LEN] = {0};

    AI_CHECK_PTR(442, pDevImplStatus);
    AI_CHECK_PTR(443, dumpPath);
    u16DevId = _MI_AI_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    for (i = 0; i < pDevImplStatus->u8MhalChnCnt; i++)
    {
        if (dumpPath[CamOsStrlen(dumpPath) - 1] == '/')
        {
            CamOsSnprintf(szFile, sizeof(szFile) - 1, "%sDev%d_MhalChn%d_Mono_%d.pcm", dumpPath, u16DevId, i, pDevImplStatus->stDevAttr.enSampleRate);
        }
        else
        {
            CamOsSnprintf(szFile, sizeof(szFile) - 1, "%s/Dev%d_MhalChn%d_Mono_%d.pcm", dumpPath, u16DevId, i, pDevImplStatus->stDevAttr.enSampleRate);
        }
        if (CamFsOpen(&pDevImplStatus->astMhalChnFile[i], szFile, AI_FILE_OPEN_FLAGS, 0644) != CAM_FS_OK)
        {
            goto fail;
        }
    }
    return MI_SUCCESS;

fail:
    for (i = 0; i < pDevImplStatus->u8MhalChnCnt; i++)
    {
        if (pDevImplStatus->astMhalChnFile[i] != NULL)
        {
            CamFsClose(pDevImplStatus->astMhalChnFile[i]);
            pDevImplStatus->astMhalChnFile[i] = NULL;
        }
    }
    return MI_AI_ERR_BUSY;
}

MI_S32 MI_AI_IMPL_CloseAllDumpMhalChnFile(_MI_AI_DevImplStatus_t *const pDevImplStatus)
{
    MI_U8 i;

    AI_CHECK_PTR(488, pDevImplStatus);
    for (i = 0; i < pDevImplStatus->u8MhalChnCnt; i++)
    {
        if (pDevImplStatus->astMhalChnFile[i] != NULL)
        {
            CamFsClose(pDevImplStatus->astMhalChnFile[i]);
            pDevImplStatus->astMhalChnFile[i] = NULL;
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_OpenDumpMiChnFile(_MI_AI_DevImplStatus_t *const pDevImplStatus, MI_S8 s8ChnGrpId, const char *const dumpPath)
{
    MI_U16 u16DevId;
    MI_U8  u8ChnCnt;
    MI_U8  i;
    char   szFile[AI_FILE_PATH_LEN] = {0};

    AI_CHECK_PTR(519, pDevImplStatus);
    AI_CHECK_PTR(520, dumpPath);
    u16DevId = _MI_AI_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    if (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART)
    {
        u8ChnCnt = MI_AI_COMMON_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode) + AI_ECHO_CHN_NUM;
    }
    else
    {
        u8ChnCnt = MI_AI_COMMON_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    }
    for (i = 0; i < u8ChnCnt; i++)
    {
        CamOsMemset(szFile, 0, sizeof(szFile));
        if (dumpPath[CamOsStrlen(dumpPath) - 1] == '/')
        {
            CamOsSnprintf(szFile, sizeof(szFile) - 1, "%sDev%d_MiChnGrp%d_Chn%d_Mono_%d.pcm", dumpPath, u16DevId, s8ChnGrpId, i, pDevImplStatus->stDevAttr.enSampleRate);
        }
        else
        {
            CamOsSnprintf(szFile, sizeof(szFile) - 1, "%s/Dev%d_MiChnGrp%d_Chn%d_Mono_%d.pcm", dumpPath, u16DevId, s8ChnGrpId, i, pDevImplStatus->stDevAttr.enSampleRate);
        }
        if (CamFsOpen(&pDevImplStatus->astChnGrpImplStatus[s8ChnGrpId].astMiChnFile[i], szFile, AI_FILE_OPEN_FLAGS, 0644) != CAM_FS_OK)
        {
            goto fail;
        }
    }
    return MI_SUCCESS;

fail:
    for (i = 0; i < u8ChnCnt; i++)
    {
        if (pDevImplStatus->astChnGrpImplStatus[s8ChnGrpId].astMiChnFile[i] != NULL)
        {
            CamFsClose(pDevImplStatus->astChnGrpImplStatus[s8ChnGrpId].astMiChnFile[i]);
            pDevImplStatus->astChnGrpImplStatus[s8ChnGrpId].astMiChnFile[i] = NULL;
        }
    }
    return MI_AI_ERR_BUSY;
}

MI_S32 MI_AI_IMPL_CloseDumpMiChnFile(_MI_AI_DevImplStatus_t *const pDevImplStatus, MI_S8 s8ChnGrpId)
{
    MI_U8 u8ChnCnt;
    MI_U8 i;

    AI_CHECK_PTR(578, pDevImplStatus);
    if (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART)
    {
        u8ChnCnt = MI_AI_COMMON_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode) + AI_ECHO_CHN_NUM;
    }
    else
    {
        u8ChnCnt = MI_AI_COMMON_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    }
    for (i = 0; i < u8ChnCnt; i++)
    {
        CamFsClose(pDevImplStatus->astChnGrpImplStatus[s8ChnGrpId].astMiChnFile[i]);
        pDevImplStatus->astChnGrpImplStatus[s8ChnGrpId].astMiChnFile[i] = NULL;
    }
    return MI_SUCCESS;
}

static void _MI_AI_IMPL_DumpMiChnDataInterleaveInKernel(_MI_AI_DevImplStatus_t *pDevImplStatus, MI_U32 u32ChnGrpId, MI_S16 *ps16Buf, MI_U32 u32Len)
{
    _MI_AI_ChnGrpImplStatus_t *pChnGrpImplStatus;
    MI_U32                     u32PhyChnCnt;
    MI_U32                     u32PhyChnSize;
    MI_U32                     u32SampleIndex;
    MI_U32                     u32SampleCountPerPhyChn;
    MI_U32                     u32FormatBytes;
    MI_U32                     u32ChnIdx;
    MI_U32                     u32ChnCntOfChnGrp;
    MI_S16                    *pEchoDataOffset;
    void                      *pSrcBuf;
    MI_S8                     *pBuf;

    MI_BUG_ON(621, pDevImplStatus == NULL);
    MI_BUG_ON(622, ps16Buf == NULL);
    MI_BUG_ON(623, u32Len == 0);
    MI_BUG_ON(624, u32ChnGrpId >= pDevImplStatus->u8ChnGrpCnt);
    pChnGrpImplStatus = &pDevImplStatus->astChnGrpImplStatus[u32ChnGrpId];
    if (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART)
    {
        u32PhyChnCnt = MI_AI_COMMON_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode) + AI_ECHO_CHN_NUM;
    }
    else
    {
        u32PhyChnCnt = MI_AI_COMMON_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    }
    u32PhyChnSize           = u32Len / u32PhyChnCnt;
    u32FormatBytes          = _MI_AI_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat);
    u32SampleCountPerPhyChn = u32PhyChnSize / u32FormatBytes;
    u32ChnCntOfChnGrp       = MI_AI_COMMON_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    pBuf                    = (MI_S8 *)ps16Buf;
    for (u32SampleIndex = 0; u32SampleIndex < u32SampleCountPerPhyChn; u32SampleIndex++)
    {
        for (u32ChnIdx = 0; u32ChnIdx < u32ChnCntOfChnGrp; u32ChnIdx++)
        {
            pSrcBuf = pBuf + (u32SampleIndex * u32ChnCntOfChnGrp + u32ChnIdx) * u32FormatBytes;
            CamFsWrite(pChnGrpImplStatus->astMiChnFile[u32ChnIdx], pSrcBuf, u32FormatBytes);
        }
    }
    if (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART)
    {
        pEchoDataOffset = (MI_S16 *)(pBuf + u32PhyChnSize * u32ChnCntOfChnGrp);
        for (u32SampleIndex = 0; u32SampleIndex < u32SampleCountPerPhyChn; u32SampleIndex++)
        {
            CamFsWrite(pChnGrpImplStatus->astMiChnFile[u32ChnCntOfChnGrp], pEchoDataOffset + u32SampleIndex * AI_ECHO_CHN_NUM, u32FormatBytes);
        }
        for (u32SampleIndex = 0; u32SampleIndex < u32SampleCountPerPhyChn; u32SampleIndex++)
        {
            CamFsWrite(pChnGrpImplStatus->astMiChnFile[u32ChnCntOfChnGrp + 1], pEchoDataOffset + u32SampleIndex * AI_ECHO_CHN_NUM + 1, u32FormatBytes);
        }
    }
}

static void _MI_AI_IMPL_DumpMiChnDataNotInterleaveInKernel(_MI_AI_DevImplStatus_t *pDevImplStatus, MI_U32 u32ChnGrpId, MI_S16 *ps16Buf, MI_U32 u32Len)
{
    _MI_AI_ChnGrpImplStatus_t *pChnGrpImplStatus;
    MI_U32                     u32PhyChnCnt;
    MI_U32                     u32PhyChnSize;
    MI_U32                     u32ChnIdx;
    MI_U32                     u32ChnCntOfChnGrp;
    MI_S16                    *pEchoDataOffset;

    MI_BUG_ON(688, pDevImplStatus == NULL);
    MI_BUG_ON(689, ps16Buf == NULL);
    MI_BUG_ON(690, u32Len == 0);
    MI_BUG_ON(691, u32ChnGrpId >= pDevImplStatus->u8ChnGrpCnt);
    pChnGrpImplStatus = &pDevImplStatus->astChnGrpImplStatus[u32ChnGrpId];
    if (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART)
    {
        u32PhyChnCnt = MI_AI_COMMON_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode) + AI_ECHO_CHN_NUM;
    }
    else
    {
        u32PhyChnCnt = MI_AI_COMMON_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    }
    u32PhyChnSize     = u32Len / u32PhyChnCnt;
    u32ChnCntOfChnGrp = MI_AI_COMMON_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    for (u32ChnIdx = 0; u32ChnIdx < u32ChnCntOfChnGrp; u32ChnIdx++)
    {
        CamFsWrite(pChnGrpImplStatus->astMiChnFile[u32ChnIdx], (MI_S8 *)ps16Buf + u32ChnIdx * u32PhyChnSize, u32PhyChnSize);
    }
    if (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART)
    {
        pEchoDataOffset = (MI_S16 *)((MI_S8 *)ps16Buf + u32ChnCntOfChnGrp * u32PhyChnSize);
        CamFsWrite(pChnGrpImplStatus->astMiChnFile[u32ChnCntOfChnGrp], pEchoDataOffset, u32PhyChnSize);
        CamFsWrite(pChnGrpImplStatus->astMiChnFile[u32ChnCntOfChnGrp + 1], (MI_S8 *)pEchoDataOffset + u32PhyChnSize, u32PhyChnSize);
    }
}

static void _MI_AI_IMPL_DumpMiChnDataInterleave(_MI_AI_DevImplStatus_t *pDevImplStatus, MI_U32 u32ChnGrpId, MI_S16 *ps16Buf, MI_U32 u32Len)
{
    _MI_AI_IMPL_DumpMiChnDataInterleaveInKernel(pDevImplStatus, u32ChnGrpId, ps16Buf, u32Len);
}

static void _MI_AI_IMPL_DumpMiChnDataNotInterleave(_MI_AI_DevImplStatus_t *pDevImplStatus, MI_U32 u32ChnGrpId, MI_S16 *ps16Buf, MI_U32 u32Len)
{
    _MI_AI_IMPL_DumpMiChnDataNotInterleaveInKernel(pDevImplStatus, u32ChnGrpId, ps16Buf, u32Len);
}

static MI_S32 _MI_AI_IMPL_DumpMiChnData(_MI_AI_DevImplStatus_t *pDevImplStatus, MI_U32 u32ChnGrpId, MI_S16 *ps16Buf, MI_U32 u32Len)
{
    MI_BUG_ON(766, pDevImplStatus == NULL);
    MI_BUG_ON(767, ps16Buf == NULL);
    MI_BUG_ON(768, u32Len == 0);
    MI_BUG_ON(769, u32ChnGrpId >= pDevImplStatus->u8ChnGrpCnt);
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

static void _MI_AI_IMPL_DumpMhalChnDataInterleaveInKernel(_MI_AI_DevImplStatus_t *pDevImplStatus, MI_S16 *ps16Buf, MI_U32 u32Len)
{
    MI_U32 u32SampleIdx;
    MI_U32 u32PhyChnIdx;
    MI_U32 u32PhyChnCnt;
    MI_S8 *ps16Sample;
    MI_U32 u32ChnDataSize;
    MI_U32 u32SampleCountPerPhyChn;
    MI_U32 u32FormatBytes;

    u32FormatBytes          = _MI_AI_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat);
    u32PhyChnCnt            = pDevImplStatus->u8MhalChnCnt;
    u32ChnDataSize          = u32Len / u32PhyChnCnt;
    u32SampleCountPerPhyChn = u32ChnDataSize / u32FormatBytes;
    for (u32SampleIdx = 0; u32SampleIdx < u32SampleCountPerPhyChn; u32SampleIdx++)
    {
        for (u32PhyChnIdx = 0; u32PhyChnIdx < u32PhyChnCnt; u32PhyChnIdx++)
        {
            ps16Sample = (MI_S8 *)ps16Buf + (u32SampleIdx * u32PhyChnCnt + u32PhyChnIdx) * u32FormatBytes;
            CamFsWrite(pDevImplStatus->astMhalChnFile[u32PhyChnIdx], ps16Sample, u32FormatBytes);
        }
    }
}

static void _MI_AI_IMPL_DumpMhalChnDataInterleave(_MI_AI_DevImplStatus_t *pDevImplStatus, MI_S16 *ps16Buf, MI_U32 u32Len)
{
    _MI_AI_IMPL_DumpMhalChnDataInterleaveInKernel(pDevImplStatus, ps16Buf, u32Len);
}

static MI_S32 _MI_AI_IMPL_DumpMhalChnData(_MI_AI_DevImplStatus_t *pDevImplStatus, MI_S16 *ps16Buf, MI_U32 u32Len)
{
    MI_BUG_ON(839, pDevImplStatus == NULL);
    MI_BUG_ON(840, ps16Buf == NULL);
    MI_BUG_ON(841, u32Len == 0);
    _MI_AI_IMPL_DumpMhalChnDataInterleave(pDevImplStatus, ps16Buf, u32Len);
    return MI_SUCCESS;
}

static void _MI_AI_IMPL_CopyDataToSysBuffer(const _MI_AI_DevImplStatus_t *const pDevImplStatus, MI_U8 u8ChnGrpId, void *const pSysBufVirAddr, MI_U32 u32BufSize)
{
    MI_U32 u32FormatBytes;
    MI_U32 u32PhyChnSize;
    MI_U32 u32AdditionalChnCnt;
    MI_U32 u32SampleCountPerPhyChn;
    MI_U32 u32SampleIndex;
    MI_U32 u32FormatIndex;
    void  *pSrcBuf;
    void  *pDstBuf;
    MI_U32 u32ChnCntOfChnGrp;
    MI_U32 u32PhyChnIdx;
    MI_S8 *pBuf = (MI_S8 *)pDevImplStatus->ps16TmpBufAddr;

    u32FormatBytes          = _MI_AI_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat);
    u32AdditionalChnCnt     = (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART) ? AI_ECHO_CHN_NUM : 0;
    u32ChnCntOfChnGrp       = MI_AI_COMMON_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    u32PhyChnSize           = u32BufSize / (u32ChnCntOfChnGrp + u32AdditionalChnCnt);
    u32SampleCountPerPhyChn = u32PhyChnSize / u32FormatBytes;
    if (pDevImplStatus->stDevAttr.bInterleaved)
    {
        for (u32SampleIndex = 0; u32SampleIndex < u32SampleCountPerPhyChn; u32SampleIndex++)
        {
            pSrcBuf = pBuf + (u32SampleIndex * pDevImplStatus->u8MhalChnCnt + u8ChnGrpId * u32ChnCntOfChnGrp) * u32FormatBytes;
            AI_CHECK_RANGE(905, pSrcBuf, pDevImplStatus->ps16TmpBufAddr, pDevImplStatus->u32TmpBufSize);
            pDstBuf = (MI_S8 *)pSysBufVirAddr + u32SampleIndex * u32ChnCntOfChnGrp * u32FormatBytes;
            AI_CHECK_RANGE(907, pDstBuf, pSysBufVirAddr, u32BufSize);
            CamOsMemcpy(pDstBuf, pSrcBuf, u32ChnCntOfChnGrp * u32FormatBytes);
        }
    }
    else
    {
        for (u32SampleIndex = 0; u32SampleIndex < u32SampleCountPerPhyChn; u32SampleIndex++)
        {
            for (u32PhyChnIdx = 0; u32PhyChnIdx < u32ChnCntOfChnGrp; u32PhyChnIdx++)
            {
                pSrcBuf = pBuf + (u32SampleIndex * pDevImplStatus->u8MhalChnCnt + u8ChnGrpId * u32ChnCntOfChnGrp + u32PhyChnIdx) * u32FormatBytes;
                AI_CHECK_RANGE(926, pSrcBuf, pDevImplStatus->ps16TmpBufAddr, pDevImplStatus->u32TmpBufSize);
                pDstBuf = (MI_S8 *)pSysBufVirAddr + (u32SampleIndex + u32PhyChnIdx * u32SampleCountPerPhyChn) * u32FormatBytes;
                AI_CHECK_RANGE(930, pDstBuf, pSysBufVirAddr, u32BufSize);
                for (u32FormatIndex = 0; u32FormatIndex < u32FormatBytes; u32FormatIndex++)
                {
                    ((MI_S8 *)pDstBuf)[u32FormatIndex] = ((MI_S8 *)pSrcBuf)[u32FormatIndex];
                }
            }
        }
    }
    if (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART)
    {
        if (pDevImplStatus->stDevAttr.bInterleaved)
        {
            for (u32SampleIndex = 0; u32SampleIndex < u32SampleCountPerPhyChn; u32SampleIndex++)
            {
                pSrcBuf = pBuf + (u32SampleIndex * pDevImplStatus->u8MhalChnCnt + (pDevImplStatus->u8MhalChnCnt / AI_CHN_PER_IF - 1) * AI_CHN_PER_IF) * u32FormatBytes;
                AI_CHECK_RANGE(952, pSrcBuf, pDevImplStatus->ps16TmpBufAddr, pDevImplStatus->u32TmpBufSize);
                pDstBuf = (MI_S8 *)pSysBufVirAddr + u32PhyChnSize * u32ChnCntOfChnGrp + u32SampleIndex * AI_ECHO_CHN_NUM * u32FormatBytes;
                AI_CHECK_RANGE(956, pDstBuf, pSysBufVirAddr, u32BufSize);
                CamOsMemcpy(pDstBuf, pSrcBuf, AI_ECHO_CHN_NUM * u32FormatBytes);
            }
        }
        else
        {
            for (u32SampleIndex = 0; u32SampleIndex < u32SampleCountPerPhyChn; u32SampleIndex++)
            {
                for (u32PhyChnIdx = 0; u32PhyChnIdx < AI_ECHO_CHN_NUM; u32PhyChnIdx++)
                {
                    pSrcBuf = pDevImplStatus->ps16TmpBufAddr + u32SampleIndex * pDevImplStatus->u8MhalChnCnt + u32PhyChnIdx
                              + (pDevImplStatus->u8MhalChnCnt / AI_CHN_PER_IF - 1) * AI_CHN_PER_IF;
                    AI_CHECK_RANGE(979, pSrcBuf, pDevImplStatus->ps16TmpBufAddr, pDevImplStatus->u32TmpBufSize);
                    pDstBuf = (MI_S16 *)pSysBufVirAddr + u32SampleCountPerPhyChn * u32ChnCntOfChnGrp + u32SampleIndex + u32PhyChnIdx * u32SampleCountPerPhyChn;
                    AI_CHECK_RANGE(983, pDstBuf, pSysBufVirAddr, u32BufSize);
                    *(MI_S16 *)pDstBuf = *(MI_S16 *)pSrcBuf;
                }
            }
        }
    }
}

static mi_sys_TaskStatus_e _MI_AI_IMPL_EnqueueAsyncOutputTaskCb(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_S32                  s32Ret;
    _MI_AI_DevImplStatus_t *pDevImplStatus = (_MI_AI_DevImplStatus_t *)pUsrData;
    MI_U8                   u8ChnGrpId;
    MI_U16                  u16DevId;

    u16DevId = _MI_AI_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    if (pstOutputTask == NULL)
    {
        DBG_INFO(1008, "MI AI device %d pstOutputTask = NULL.\n", u16DevId);
        return E_MI_SYS_TASK_RETRY_LATER;
    }
    if (pstOutputTask->pastOutputPortBufInfo[0] == NULL)
    {
        DBG_INFO(1014, "MI AI device %d pastOutputPortBufInfo = NULL.\n", u16DevId);
        return E_MI_SYS_TASK_DROP;
    }
    u8ChnGrpId = pstOutputTask->u16ChnId;
    if (pDevImplStatus->astChnGrpImplStatus[u8ChnGrpId].u8RefCnt == 0)
    {
        DBG_INFO(1022, "MI AI device %d Channel group %d has not enable.\n", u16DevId, u8ChnGrpId);
        return E_MI_SYS_TASK_DROP;
    }
    if (pDevImplStatus->eDevStatus != E_MI_AI_STATUS_STARTED)
    {
        DBG_INFO(1028, "MI AI device %d has not start dma.\n", u16DevId);
        return E_MI_SYS_TASK_DROP;
    }
    CamOsMutexLock(&pDevImplStatus->stResourceLock);
    if (pDevImplStatus->ps16TmpBufAddr == NULL)
    {
        DBG_INFO(1037, "MI AI device %d has not attached interface.\n", u16DevId);
        s32Ret = E_MI_SYS_TASK_DROP;
        goto UNLOCK_AND_RETURN;
    }
    pDevImplStatus->astChnGrpImplStatus[u8ChnGrpId].u64ReadTotalFrmCnt++;
    pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u64SeqNum = pDevImplStatus->astChnGrpImplStatus[u8ChnGrpId].u64BufIndex++;
    _MI_AI_IMPL_CopyDataToSysBuffer(pDevImplStatus, u8ChnGrpId, pstOutputTask->pastOutputPortBufInfo[0]->stRawData.pVirAddr,
                                    pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u32BufSize);
    CamOsRwsemDownWrite(&pDevImplStatus->stMiChnGrpFileLock);
    if (pDevImplStatus->astChnGrpImplStatus[u8ChnGrpId].bDumpMiChnEnable == TRUE)
    {
        _MI_AI_IMPL_DumpMiChnData(pDevImplStatus, u8ChnGrpId, pstOutputTask->pastOutputPortBufInfo[0]->stRawData.pVirAddr,
                                  pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u32BufSize);
    }
    CamOsRwsemUpWrite(&pDevImplStatus->stMiChnGrpFileLock);
    pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u32ContentSize = pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u32BufSize;
    DBG_INFO(1065, "MI AI device %d Chn group %d the current buffer Pts:[%llu].\n", u16DevId, u8ChnGrpId, pDevImplStatus->u64BufPts);
    pstOutputTask->pastOutputPortBufInfo[0]->u64Pts = pDevImplStatus->u64BufPts;
    s32Ret                                          = E_MI_SYS_TASK_DONE;

UNLOCK_AND_RETURN:
    CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
    return s32Ret;
}

static MI_BOOL _MI_AI_IMPL_HasChnGrpEnable(const _MI_AI_DevImplStatus_t *const pDevImplStatus)
{
    MI_U8 i;

    for (i = 0; i < pDevImplStatus->u8ChnGrpCnt; i++)
    {
        if (pDevImplStatus->astChnGrpImplStatus[i].u8RefCnt)
        {
            return TRUE;
        }
    }
    return FALSE;
}

static MI_S32 _MI_AI_IMPL_OnPollingAsyncOutputTaskConfigCb(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig, MI_U32 u32TimeoutMs, void *pUsrData)
{
    MI_S32                  s32Ret;
    MI_U8                   u8ChnGrpIdx;
    _MI_AI_DevImplStatus_t *pDevImplStatus = (_MI_AI_DevImplStatus_t *)pUsrData;
    MI_U16                  u16DevId;
    MI_U32                  u32ReadSize;
    MI_U32                  u32FormatBytes;
    MI_U32                  u32DmaAvailableSize = 0;
    MI_U64                  u64CurPts;
    MI_U64                  u64DurationUs;
    MI_U32                  u32AdditionalChnCnt;
    MHAL_AI_Dma_e           enMhalDmaIdx;

    u16DevId = _MI_AI_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    if (pDevImplStatus->eDevStatus != E_MI_AI_STATUS_STARTED)
    {
        DBG_INFO(1125, "MI AI device %d has not enable dma.\n", u16DevId);
        return E_MI_ERR_NOT_ENABLE;
    }
    u32FormatBytes = _MI_AI_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat);
    CamOsMutexLock(&pDevImplStatus->stResourceLock);
    if (pDevImplStatus->ps16TmpBufAddr == NULL)
    {
        DBG_INFO(1135, "MI AI device %d has not init tmp buffer.\n", u16DevId);
        s32Ret = E_MI_ERR_NOT_ENABLE;
        goto UNLOCK_AND_RETURN;
    }

NEXT_CHN_RETRY:
    if (!_MI_AI_IMPL_HasChnGrpEnable(pDevImplStatus))
    {
        DBG_INFO(1145, "MI AI device %d does not has any enabled channel group.\n", u16DevId);
        s32Ret = E_MI_ERR_NOT_ENABLE;
        goto UNLOCK_AND_RETURN;
    }
    u8ChnGrpIdx = pDevImplStatus->u8CurProcessChnGrpIdx;
    MI_BUG_ON(1151, u8ChnGrpIdx >= pDevImplStatus->u8ChnGrpCnt);
    if (u8ChnGrpIdx == 0)
    {
        u32ReadSize = pDevImplStatus->u8MhalChnCnt * u32FormatBytes * pDevImplStatus->stDevAttr.u32PeriodSize;
        MI_BUG_ON(1157, u32ReadSize > pDevImplStatus->u32TmpBufSize);
        _MI_AI_IMPL_CheckDevXrun(u16DevId);
        s32Ret = MI_AI_COMMON_MhalGetCurrDataLen(u16DevId, &u32DmaAvailableSize);
        DBG_INFO(1163, "MI_AI_COMMON_MhalGetCurrDataLen dev[%d] len=[%d].\n", u16DevId, u32DmaAvailableSize);
        if (s32Ret != MI_SUCCESS || u32DmaAvailableSize == 0)
        {
            _MI_AI_IMPL_CheckDevXrun(u16DevId);
            DBG_INFO(1167, "MI AI device %d the result of MHAL_AUDIO_GetPcmInCurrDataLen may be XRUN!\ns32Ret[%d], u32DmaAvailableSize[%d]\n", u16DevId, s32Ret, u32DmaAvailableSize);
            s32Ret = E_MI_ERR_CHN_NO_CONTENT;
            goto UNLOCK_AND_RETURN;
        }
        if (u32DmaAvailableSize < u32ReadSize)
        {
            DBG_INFO(1179, "MI AI device %d dma available data size is not enough.\nu32DmaAvailableSize[%d], u32ReadSize[%d]\n", u16DevId, u32DmaAvailableSize, u32ReadSize);
            s32Ret = E_MI_ERR_CHN_NO_CONTENT;
            goto UNLOCK_AND_RETURN;
        }
        u64DurationUs = (MI_U64)(u32DmaAvailableSize - u32ReadSize) * 1000000;
        u64DurationUs = u64DurationUs / u32FormatBytes;
        u64DurationUs = u64DurationUs / pDevImplStatus->u8MhalChnCnt;
        u64DurationUs = u64DurationUs / pDevImplStatus->stDevAttr.enSampleRate;
        g_miSysInternalApis.mi_sys_GetCurPts(&u64CurPts);
        pDevImplStatus->u64BufPts = u64CurPts - u64DurationUs;
        _MI_AI_IMPL_CheckDevXrun(u16DevId);
        enMhalDmaIdx = MI_AI_COMMON_MiDevToMhalDev(u16DevId);
        DBG_INFO(1198, "MHAL_AUDIO_AI_Read_Data enAiDma[%d] pRdBuffer[%p] u32Size[%d].\n", enMhalDmaIdx, pDevImplStatus->ps16TmpBufAddr, u32ReadSize);
        s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_Read_Data(enMhalDmaIdx, pDevImplStatus->ps16TmpBufAddr, u32ReadSize);
        if (s32Ret < 0)
        {
            _MI_AI_IMPL_CheckDevXrun(u16DevId);
            DBG_WRN(1204, "MI AI device %d failed to call MHAL_AUDIO_ReadDataIn, error[%d].\n", u16DevId, s32Ret);
            s32Ret = E_MI_ERR_CHN_NO_CONTENT;
            goto UNLOCK_AND_RETURN;
        }
        pDevImplStatus->u64ReadDataFromMhalCount++;
        CamOsRwsemDownWrite(&pDevImplStatus->stMhalChnFileLock);
        if (pDevImplStatus->bDumpMhalChnEnable == TRUE)
        {
            _MI_AI_IMPL_DumpMhalChnData(pDevImplStatus, pDevImplStatus->ps16TmpBufAddr, u32ReadSize);
        }
        CamOsRwsemUpWrite(&pDevImplStatus->stMhalChnFileLock);
        u32AdditionalChnCnt              = (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART) ? AI_ECHO_CHN_NUM : 0;
        pDevImplStatus->u32ChnGrpBufSize = u32ReadSize / pDevImplStatus->u8MhalChnCnt * (MI_AI_COMMON_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode) + u32AdditionalChnCnt);
    }
    pDevImplStatus->u8CurProcessChnGrpIdx++;
    if (pDevImplStatus->u8CurProcessChnGrpIdx >= pDevImplStatus->u8ChnGrpCnt)
    {
        pDevImplStatus->u8CurProcessChnGrpIdx = 0;
    }
    if (pDevImplStatus->astChnGrpImplStatus[u8ChnGrpIdx].u8RefCnt == 0)
    {
        goto NEXT_CHN_RETRY;
    }
    pstOutBufConfig->u16ChnId                                       = u8ChnGrpIdx;
    pstOutBufConfig->bNeedAllocOutputBuf[0]                         = TRUE;
    pstOutBufConfig->astOutputPortPerfBufConfig[0].eBufType         = E_MI_SYS_BUFDATA_RAW;
    pstOutBufConfig->astOutputPortPerfBufConfig[0].u32Flags         = MI_SYS_MAP_VA;
    pstOutBufConfig->astOutputPortPerfBufConfig[0].stRawCfg.u32Size = pDevImplStatus->u32ChnGrpBufSize;
    pstOutBufConfig->astOutputPortPerfBufConfig[0].u64TargetPts     = MI_SYS_INVALID_PTS;
    s32Ret                                                          = MI_SUCCESS;

UNLOCK_AND_RETURN:
    CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
    return s32Ret;
}

static MI_AI_If_e _MI_AI_IMPL_GetI2sRxIfFromI2sRxSet(MI_U8 u8I2sRxIdx);

static MI_S32 _MI_AI_IMPL_OpenDma(MI_U16 u16DevId);
static MI_S32 _MI_AI_IMPL_AttachDma(MI_U16 u16DevId);
static MI_S32 _MI_AI_IMPL_StartDma(MI_U16 u16DevId);
static MI_S32 _MI_AI_IMPL_CloseDma(MI_U16 u16DevId);
static MI_BOOL _MI_AI_IMPL_IsNormalDevice(MI_U16 u16DevId);
static MI_S32 _MI_AI_IMPL_InitTimer(MI_U16 u16DevId);
static MI_S32 _MI_AI_IMPL_DeinitTimer(MI_U16 u16DevId);

static MI_S32 _MI_AI_IMPL_Suspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_U16                  u16DevId;
    _MI_AI_DevImplStatus_t *pDevImplStatus = (_MI_AI_DevImplStatus_t *)pUsrData;
    MI_S32                  s32Ret;

    u16DevId       = _MI_AI_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    if (pDevImplStatus->eDevStatus > E_MI_AI_STATUS_OPENED)
    {
        _MI_AI_IMPL_DeinitTimer(u16DevId);
        CamOsMutexLock(&pDevImplStatus->stResourceLock);
        s32Ret = _MI_AI_IMPL_CloseDma(u16DevId);
        CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1298, "MI AI device %d failed to close dma.\n", u16DevId);
        }
        DBG_INFO(1300, "MI AI device %d close dma successfully.\n", u16DevId);
    }
    MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_Suspend();
    return MI_SUCCESS;
}

static void _MI_AI_IMPL_RestoreI2sConfig(void)
{
    MI_AUDIO_I2sConfig_t stI2sConfig;
    MI_U8                u8I2sRxIdx;
    MI_U8                u8RefCnt;

    for (u8I2sRxIdx = 0; u8I2sRxIdx < AI_I2S_SET_NUM; u8I2sRxIdx++)
    {
        if (g_au8I2sRxRefCnt[u8I2sRxIdx])
        {
            u8RefCnt                     = g_au8I2sRxRefCnt[u8I2sRxIdx];
            stI2sConfig                  = g_aI2sRxConfig[u8I2sRxIdx].stExteCfg;
            g_au8I2sRxRefCnt[u8I2sRxIdx] = 0;
            MI_AI_IMPL_SetI2sConfig(_MI_AI_IMPL_GetI2sRxIfFromI2sRxSet(u8I2sRxIdx), &stI2sConfig);
            g_au8I2sRxRefCnt[u8I2sRxIdx] = u8RefCnt;
        }
    }
}

static MI_S32 _MI_AI_IMPL_Resume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_U16                  u16DevId;
    MI_S32                  s32Ret;
    _MI_AI_DevImplStatus_t *pDevImplStatus = (_MI_AI_DevImplStatus_t *)pUsrData;

    u16DevId       = _MI_AI_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_Resume();
    if (pDevImplStatus->eDevStatus > E_MI_AI_STATUS_OPENED)
    {
        s32Ret = _MI_AI_IMPL_OpenDma(u16DevId);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1333, "MI AI device %d failed to open dma. \n", u16DevId);
            return s32Ret;
        }
        _MI_AI_IMPL_RestoreI2sConfig();
        s32Ret = _MI_AI_IMPL_AttachDma(u16DevId);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1350, "MI AI device %d failed to attach dma. \n", u16DevId);
            return s32Ret;
        }
        if (_MI_AI_IMPL_IsNormalDevice(u16DevId) && !pDevImplStatus->bUsedDmaInterrupt)
        {
            s32Ret = _MI_AI_IMPL_InitTimer(u16DevId);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(1362, "MI AI device %d failed to init timer. \n", u16DevId);
                return s32Ret;
            }
        }
        if (pDevImplStatus->eDevStatus == E_MI_AI_STATUS_STARTED)
        {
            s32Ret = _MI_AI_IMPL_StartDma(u16DevId);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(1380, "MI AI device %d failed to start dma.\n", u16DevId);
                return s32Ret;
            }
        }
    }
    return MI_SUCCESS;
}

static MI_BOOL _MI_AI_IMPL_IsNormalDevice(MI_U16 u16DevId)
{
    return !AI_IS_PASSTHROUGH_DEV(u16DevId);
}

static MI_S32 _MI_AI_IMPL_RegisterDevice(MI_U16 u16DevId)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    mi_sys_ModuleDevInfo_t *pstModuleDevInfo;
    MI_SYS_DRV_HANDLE       hDevSysHandle;

    AI_CHECK_DEV(1417, u16DevId);
    pDevImplStatus   = &g_pImplStatus[u16DevId];
    pstModuleDevInfo = CamOsMemAlloc(sizeof(*pstModuleDevInfo));
    if (pstModuleDevInfo == NULL)
    {
        DBG_ERR(1422, "MI AI device %d failed to alloc memory for mi_sys_ModuleDevInfo_t.\n", u16DevId);
        return MI_AI_ERR_NOMEM;
    }
    CamOsMemset(pstModuleDevInfo, 0, sizeof(*pstModuleDevInfo));
    pstModuleDevInfo->eModuleId = E_MI_MODULE_ID_AI;
    pstModuleDevInfo->u8DevId   = u16DevId;
    if (_MI_AI_IMPL_IsNormalDevice(u16DevId))
    {
        pstModuleDevInfo->u16DevChnNum                                      = AI_MAX_CHNGRP_NUM;
        pstModuleDevInfo->u8DevInputPortNum                                 = 0;
        pstModuleDevInfo->u8DevOutputPortNum                                = 1;
        pstModuleDevInfo->u8DevPassNum                                      = 1;
        pstModuleDevInfo->astDevPassOps[0].EnqueueAsyncOutputTask           = _MI_AI_IMPL_EnqueueAsyncOutputTaskCb;
        pstModuleDevInfo->astDevPassOps[0].OnPollingAsyncOutputTaskConfig   = _MI_AI_IMPL_OnPollingAsyncOutputTaskConfigCb;
        pstModuleDevInfo->astDevPassOps[0].OnSuspend                        = _MI_AI_IMPL_Suspend;
        pstModuleDevInfo->astDevPassOps[0].OnResume                         = _MI_AI_IMPL_Resume;
    }
    pstModuleDevInfo->u8ThreadPriority = g_threadPriority;
    MI_BUG_ON(1445, gp_stMiAiModRefDbgOpsParam == NULL);
    MI_BUG_ON(1446, gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps == NULL);
    hDevSysHandle = g_miSysInternalApis.mi_sys_RegisterDev(pstModuleDevInfo, pDevImplStatus, gp_stMiAiModRefDbgOpsParam, MI_DEVICE_GetSelfDir_ai());
    if (hDevSysHandle == NULL)
    {
        DBG_ERR(1457, "MI AI device %d fail to register dev.\n", u16DevId);
        s32Ret = MI_AI_ERR_BUSY;
        goto FREE_SYS_MODULE_DEV_INFO;
    }
    pDevImplStatus->hDevSysHandle = hDevSysHandle;

FREE_SYS_MODULE_DEV_INFO:
    CamOsMemRelease(pstModuleDevInfo);
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_UnRegisterDevice(MI_U16 u16DevId)
{
    MI_S32                  s32Ret;
    _MI_AI_DevImplStatus_t *pDevImplStatus;

    AI_CHECK_DEV(1484, u16DevId);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    s32Ret         = g_miSysInternalApis.mi_sys_UnRegisterDev(pDevImplStatus->hDevSysHandle);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1490, "MI AI device %d fail to unregister dev.\n", u16DevId);
        return s32Ret;
    }
    pDevImplStatus->hDevSysHandle = NULL;
    return s32Ret;
}

static MI_BOOL _MI_AI_IMPL_AllDeviceIsClosed(void)
{
    MI_U8 i;

    for (i = 0; i < AI_DEV_STATUS_NUM; i++)
    {
        if (g_pImplStatus[i].eDevStatus != E_MI_AI_STATUS_UNINIT)
        {
            return FALSE;
        }
    }
    return TRUE;
}

MI_S32 MI_AI_IMPL_CheckAndPrintModulePara(void)
{
    MI_U8 u8Idx;

    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_AI", "bUsedDmaInterrupt", E_MI_MODPARAMTYPE_MI_BOOL, &g_bUsedDmaInterrupt);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_AI", "ThreadPriority", E_MI_MODPARAMTYPE_MI_S32, &g_threadPriority);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_AI", "DmaBufferSize", E_MI_MODPARAMTYPE_MI_S32, &g_dmaBufferSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_AI", "TriggerIntervalMs", E_MI_MODPARAMTYPE_MI_U32, sizeof(g_triggerIntervalMs) / sizeof(g_triggerIntervalMs[0]), g_triggerIntervalMs, &g_u32ArraySize);
    MI_BUG_ON(1527, g_u32ArraySize > AI_MAX_DEV_NUM);
    if (g_u32ArraySize == 0)
    {
        CamOsMemset(g_triggerIntervalMs, 0, sizeof(g_triggerIntervalMs));
    }
    CamOsPrintf("\x01"
                "7\x1b[1;32m\n---------- start dump AI module para info ----------\n\x1b[0m");
    CamOsPrintf("\x01"
                "7\x1b[1;32mDmaBufferSize:%dK\x1b[0m",
                g_dmaBufferSize);
    CamOsPrintf("\x01"
                "7\x1b[1;32mThreadPriority:%d\x1b[0m",
                g_threadPriority);
    CamOsPrintf("\x01"
                "7\x1b[1;32mbUsedDmaInterrupt:%s\x1b[0m",
                g_bUsedDmaInterrupt ? "TRUE" : "FALSE");
    for (u8Idx = 0; u8Idx < g_u32ArraySize; u8Idx++)
    {
        CamOsPrintf("\x01"
                    "7\x1b[1;32mDev[%d] TriggerIntervalMs:%d\x1b[0m",
                    u8Idx, g_triggerIntervalMs[u8Idx]);
    }
    CamOsPrintf("\x01"
                "7\x1b[1;32m\n----------- end dump AI module para info -----------\n\x1b[0m");
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_Init(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!g_stModInfo.bModInit)
    {
        s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_Init(NULL);
        if (s32Ret == MI_SUCCESS)
        {
            g_stModInfo.bModInit = TRUE;
            DBG_INFO(1559, "MI_AI call MHAL_AUDIO_Init successfully.\n");
        }
        else
        {
            DBG_ERR(1563, "MI_AI failed to call MHAL_AUDIO_Init.\n");
        }
    }
    return s32Ret;
}

MI_S32 MI_AI_IMPL_DeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (_MI_AI_IMPL_AllDeviceIsClosed() && g_stModInfo.bModInit == TRUE)
    {
        s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_DeInit();
        g_stModInfo.bModInit = FALSE;
        if (s32Ret == MI_SUCCESS)
        {
            DBG_INFO(1585, "MI_AI call MHAL_AUDIO_DeInit successfully.\n");
        }
        else
        {
            DBG_ERR(1589, "MI_AI call failed to call MHAL_AUDIO_DeInit.\n");
        }
    }
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_AllocDmaBuffer(MI_U16 u16DevId)
{
    MI_S32                  s32Ret;
    MS_U32                  u32DmaBufferSize;
    MI_U32                  u32FormatBytes;
    MI_U8                   u8BufName[64];
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MI_U32                  u32PeroidSizeOfApp;

    AI_CHECK_DEV(1638, u16DevId);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    u32FormatBytes = _MI_AI_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat);
    if (g_dmaBufferSize != 0 && (g_dmaBufferSize % 4) == 0)
    {
        DBG_INFO(1646, "MI AI device %d use dma buffer size from customer!!!\n", u16DevId);
        DBG_INFO(1647, "MI AI device %d dma Buffer Size:%uk\n", u16DevId, g_dmaBufferSize);
        pDevImplStatus->u32DmaBufSize = g_dmaBufferSize * 1024;
    }
    else if (pDevImplStatus->stUserCfgMiscInfo.u32UserDmaBufSize != 0 && (pDevImplStatus->stUserCfgMiscInfo.u32UserDmaBufSize % 4) == 0)
    {
        DBG_INFO(1654, "MI AI device %d use dma buffer size from ini config !!!\n", u16DevId);
        DBG_INFO(1655, "MI AI device %d dma Buffer Size:%uk\n", u16DevId, pDevImplStatus->stUserCfgMiscInfo.u32UserDmaBufSize);
        pDevImplStatus->u32DmaBufSize = pDevImplStatus->stUserCfgMiscInfo.u32UserDmaBufSize * 1024;
    }
    else
    {
        DBG_INFO(1661, "MI AI device %d use dma buffer size from SDK setting!!!\n", u16DevId);
        u32PeroidSizeOfApp = pDevImplStatus->u8MhalChnCnt * u32FormatBytes * pDevImplStatus->stDevAttr.u32PeriodSize;
        u32DmaBufferSize   = u32PeroidSizeOfApp * 16;
        if (u32DmaBufferSize <= 64 * 1024)
        {
            u32DmaBufferSize = 64 * 1024;
        }
        else if (u32DmaBufferSize <= 128 * 1024)
        {
            u32DmaBufferSize = 128 * 1024;
        }
        else if (u32DmaBufferSize < 256 * 1024)
        {
            u32DmaBufferSize = 256 * 1024;
        }
        if (u32FormatBytes % 2 != 0)
        {
            if (u32DmaBufferSize == 256 * 1024)
            {
                u32DmaBufferSize = 128 * 1024;
            }
            u32DmaBufferSize = u32DmaBufferSize / 2 * u32FormatBytes;
            MI_BUG_ON(1686, u32DmaBufferSize == 0);
        }
        pDevImplStatus->u32DmaBufSize = u32DmaBufferSize;
    }
    CamOsMemset(u8BufName, 0, sizeof(u8BufName));
    CamOsSnprintf(u8BufName, sizeof(u8BufName) - 1, "ai-Dev%d-dma", u16DevId);
    s32Ret = g_miSysInternalApis.mi_sys_PrivateDevChnHeapAlloc(pDevImplStatus->hDevSysHandle, 0, NULL, u8BufName, pDevImplStatus->u32DmaBufSize, &pDevImplStatus->u64DmaBufPhyAddr, FALSE);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1696, "MI AI device %d failed to alloc sys private device channel heap!!!\n", u16DevId);
        goto ERROR_RETURN;
    }
    DBG_INFO(1700, "MI AI device %d alloc dma buffer by mi_sys_PrivateDevChnHeapAlloc, phy addr[%lld] len[%d].\n", u16DevId, pDevImplStatus->u64DmaBufPhyAddr, pDevImplStatus->u32DmaBufSize);
    pDevImplStatus->pDmaBufVirAddr = g_miSysInternalApis.mi_sys_Vmap(pDevImplStatus->u64DmaBufPhyAddr, pDevImplStatus->u32DmaBufSize, FALSE);
    if (pDevImplStatus->pDmaBufVirAddr == NULL)
    {
        DBG_ERR(1709, "MI AI device %d failed to vmap alloc buffer!!!\n", u16DevId);
        s32Ret = MI_AI_ERR_NOMEM;
        goto FREE_MMA_BUF;
    }
    DBG_INFO(1714, "MI AI device %d dma buffer addr, phy addr[%llu] vir addr[%px].\n", u16DevId, pDevImplStatus->u64DmaBufPhyAddr, pDevImplStatus->pDmaBufVirAddr);
    CamOsMemset(pDevImplStatus->pDmaBufVirAddr, 0, pDevImplStatus->u32DmaBufSize);
    return s32Ret;

FREE_MMA_BUF:
    g_miSysInternalApis.mi_sys_PrivateDevChnHeapFree(pDevImplStatus->hDevSysHandle, 0, pDevImplStatus->u64DmaBufPhyAddr);

ERROR_RETURN:
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_FreeDmaBuffer(MI_U16 u16DevId)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret = MI_SUCCESS;

    AI_CHECK_DEV(1738, u16DevId);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    if (pDevImplStatus->pDmaBufVirAddr != NULL)
    {
        g_miSysInternalApis.mi_sys_UnVmap(pDevImplStatus->pDmaBufVirAddr);
        pDevImplStatus->pDmaBufVirAddr = NULL;
    }
    if (pDevImplStatus->u64DmaBufPhyAddr != 0)
    {
        s32Ret = g_miSysInternalApis.mi_sys_PrivateDevChnHeapFree(pDevImplStatus->hDevSysHandle, 0, pDevImplStatus->u64DmaBufPhyAddr);
        if (s32Ret == MI_SUCCESS)
        {
            DBG_INFO(1752, "MI_AI call mi_sys_PrivateDevChnHeapFree successfully.\n");
        }
        else
        {
            DBG_ERR(1756, "MI_AI call failed to call mi_sys_PrivateDevChnHeapFree.\n");
        }
        pDevImplStatus->u64DmaBufPhyAddr = 0;
        pDevImplStatus->u32DmaBufSize    = 0;
    }
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_OpenDma(MI_U16 u16DevId)
{
    MI_S32                  s32Ret;
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MHAL_AI_Dma_e           enMhalDmaIdx;
    MHAL_AUDIO_PcmCfg_t     stDmaConfig;
    MI_U32                  u32FormatBytes;
    MI_U32                  u32IrqPeriodSize;

    AI_CHECK_DEV(1781, u16DevId);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsMutexLock(&pDevImplStatus->stResourceLock);
    enMhalDmaIdx   = MI_AI_COMMON_MiDevToMhalDev(u16DevId);
    u32FormatBytes = _MI_AI_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat);
    CamOsMemset(&stDmaConfig, 0, sizeof(stDmaConfig));
    stDmaConfig.enRate = _MI_AI_IMPL_MiSampleRateToMhalSampleRate(pDevImplStatus->stDevAttr.enSampleRate);
    if (stDmaConfig.enRate == E_MHAL_AUDIO_RATE_96K || stDmaConfig.enRate == E_MHAL_AUDIO_RATE_192K)
    {
        stDmaConfig.enRate = E_MHAL_AUDIO_RATE_48K;
    }
    stDmaConfig.enWidth     = _MI_AI_IMPL_MiFormatToMhalBitWidth(pDevImplStatus->stDevAttr.enFormat);
    stDmaConfig.u16Channels = pDevImplStatus->u8MhalChnCnt;
    if (_MI_AI_IMPL_IsNormalDevice(u16DevId))
    {
        stDmaConfig.bInterleaved   = TRUE;
        stDmaConfig.pu8DmaArea     = pDevImplStatus->pDmaBufVirAddr;
        stDmaConfig.phyDmaAddr     = pDevImplStatus->u64DmaBufPhyAddr;
        stDmaConfig.u32BufferSize  = pDevImplStatus->u32DmaBufSize;
        stDmaConfig.u8IsOnlyEvenCh = FALSE;
        u32IrqPeriodSize           = u32FormatBytes * pDevImplStatus->stDevAttr.u32PeriodSize * stDmaConfig.u16Channels;
        if (pDevImplStatus->bUsedDmaInterrupt)
        {
            if (u32IrqPeriodSize > 64)
            {
                u32IrqPeriodSize = u32IrqPeriodSize / 64 * 64;
            }
            else
            {
                u32IrqPeriodSize = 64;
            }
        }
        stDmaConfig.u32PeriodSize      = u32IrqPeriodSize;
        pDevImplStatus->u32TriggerSize = stDmaConfig.u32PeriodSize;
        pDevImplStatus->u64TriggerUs   = (MI_U64)stDmaConfig.u32PeriodSize * 1000000 / pDevImplStatus->stDevAttr.enSampleRate / u32FormatBytes / stDmaConfig.u16Channels;
        DBG_INFO(1828, "MI AI triggerSize is %d\n", pDevImplStatus->u32TriggerSize);
    }
    DBG_INFO(1831,
             "MHAL_AUDIO_AI_Config enAiDma[%d] enRate[%d] enWidth[%d] u16Channels[%d]\n    bInterleaved[%d] pu8DmaArea[%p] phyDmaAddr[0x%llx] u32BufferSize[%d] u32PeriodSize[%d]\n    u8IsOnlyEvenCh[%d] enChMode[%d] bUsedDmaInterrupt[%d]\n",
             enMhalDmaIdx, stDmaConfig.enRate, stDmaConfig.enWidth, stDmaConfig.u16Channels, stDmaConfig.bInterleaved, stDmaConfig.pu8DmaArea, stDmaConfig.phyDmaAddr, stDmaConfig.u32BufferSize,
             stDmaConfig.u32PeriodSize, stDmaConfig.u8IsOnlyEvenCh, stDmaConfig.enChMode, pDevImplStatus->bUsedDmaInterrupt);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_Config(enMhalDmaIdx, &stDmaConfig);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1842, "MI AI device %d failed to call MHAL_AUDIO_AI_Config.\n", u16DevId);
        goto UNLOCK_RESOURCE;
    }
    DBG_INFO(1847, "MI AI device %d call MHAL_AUDIO_AI_Config successfully.\n", u16DevId);
    DBG_INFO(1851, "MHAL_AUDIO_AI_Open enAiDma[%d].\n", enMhalDmaIdx);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_Open(enMhalDmaIdx);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1855, "MI AI device %d failed to call MHAL_AUDIO_AI_Open.\n", u16DevId);
        goto UNLOCK_RESOURCE;
    }
    DBG_INFO(1860, "MI AI device %d call MHAL_AUDIO_AI_Open successfully.\n", u16DevId);

UNLOCK_RESOURCE:
    CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_AttachDma(MI_U16 u16DevId)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MHAL_AI_Attach_t        attach;
    MHAL_AI_Dma_e           enAiDma;
    MI_S32                  s32Ret;
    MI_U8                   i;

    AI_CHECK_DEV(1882, u16DevId);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    enAiDma        = MI_AI_COMMON_MiDevToMhalDev(u16DevId);
    CamOsMutexLock(&pDevImplStatus->stResourceLock);
    CamOsMemset(&attach, 0, sizeof(attach));
    attach.enAiDma = enAiDma;
    for (i = 0; i < E_MHAL_AI_DMA_CH_SLOT_TOTAL; i++)
    {
        if (i < pDevImplStatus->u8MhalChnCnt / AI_CHN_PER_IF)
        {
            attach.aenAiIf[i] = MI_AI_COMMON_MiIfToMhalIf(pDevImplStatus->aenAiIfs[i]);
        }
        else
        {
            attach.aenAiIf[i] = E_MHAL_AI_IF_NONE;
        }
    }
    DBG_INFO(1905, "MHAL_AUDIO_AI_Attach enAiDma[%d].\n", attach.enAiDma);
    for (i = 0; i < E_MHAL_AI_DMA_CH_SLOT_TOTAL; i++)
    {
        DBG_INFO(1908, "aenAiIf[%d] = %d.\n", i, attach.aenAiIf[i]);
    }
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_Attach(&attach);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1914, "MI AI device %d failed to call MHAL_AUDIO_AI_Attach.\n", u16DevId);
        goto exit;
    }
    DBG_INFO(1919, "MI AI device %d call MHAL_AUDIO_AI_Attach successfully.\n", u16DevId);

exit:
    CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_StartDma(MI_U16 u16DevId)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MHAL_AI_Dma_e           enAiDma;
    MI_S32                  s32Ret;

    AI_CHECK_DEV(1939, u16DevId);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsMutexLock(&pDevImplStatus->stResourceLock);
    enAiDma = MI_AI_COMMON_MiDevToMhalDev(u16DevId);
    DBG_INFO(1948, "MHAL_AUDIO_AI_Start enAiDma[%d].\n", enAiDma);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_Start(enAiDma);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1952, "MI AI device %d failed to call MHAL_AUDIO_AI_Start.\n", u16DevId);
        goto exit;
    }
    DBG_INFO(1957, "MI AI device %d call MHAL_AUDIO_AI_Start successfully.\n", u16DevId);

exit:
    CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_CloseDma(MI_U16 u16DevId)
{
    MHAL_AI_Dma_e           enMhalDmaIdx;
    MI_S32                  s32Ret;
    _MI_AI_DevImplStatus_t *pDevImplStatus;

    AI_CHECK_DEV(1977, u16DevId);
    enMhalDmaIdx   = MI_AI_COMMON_MiDevToMhalDev(u16DevId);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    if (pDevImplStatus->eDevStatus == E_MI_AI_STATUS_STARTED)
    {
        DBG_INFO(1983, "MHAL_AUDIO_AI_Stop enAiDma[%d].\n", enMhalDmaIdx);
        s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_Stop(enMhalDmaIdx);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1987, "MI AI device %d failed to call MHAL_AUDIO_AI_Stop.\n", u16DevId);
        }
    }
    if (AI_IS_ATTACHED(pDevImplStatus->eDevStatus))
    {
        DBG_INFO(1993, "MHAL_AUDIO_AI_Close enAiDma[%d].\n", enMhalDmaIdx);
        s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_Close(enMhalDmaIdx);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1997, "MI AI device %d failed to call MHAL_AUDIO_AI_Close.\n", u16DevId);
        }
    }
    return MI_SUCCESS;
}

static void _MI_AI_IMPL_HwWdmaCb(void *pUsrData)
{
    CamOsTimespec_t         stMonotonicTime;
    _MI_AI_DevImplStatus_t *pDevImplStatus = (_MI_AI_DevImplStatus_t *)pUsrData;

    if (pDevImplStatus == NULL)
    {
        return;
    }
    CamOsGetMonotonicTime(&stMonotonicTime);
    pDevImplStatus->stLastMonotonicTime = pDevImplStatus->stCurMonotonicTime;
    pDevImplStatus->stCurMonotonicTime  = stMonotonicTime;
    CamOsAtomicIncReturn(&pDevImplStatus->u32TriggerIsrCnt);
    if (pDevImplStatus->hDevSysHandle != NULL)
    {
        g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pDevImplStatus->hDevSysHandle, 0, -1, FALSE);
    }
}

static void _MI_AI_IMPL_DoXrunCb(void *pUsrData)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus = (_MI_AI_DevImplStatus_t *)pUsrData;

    if (pDevImplStatus == NULL)
    {
        return;
    }
    if (pDevImplStatus->hDevSysHandle != NULL)
    {
        g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pDevImplStatus->hDevSysHandle, 0, -1, FALSE);
    }
    CamOsAtomicIncReturn(&pDevImplStatus->u32XrunIsrCnt);
}

static MI_S32 _MI_AI_IMPL_MhalIsrConfig(MI_U16 u16DevId, MI_BOOL bEnable)
{
    MI_S32                         s32Ret;
    MHAL_AI_Dma_e                  enMhalDma;
    MHAL_AUDIO_IntCallBackConfig_t stMhalIsrCallbackCfg;
    _MI_AI_DevImplStatus_t        *pDevImplStatus;

    enMhalDma = MI_AI_COMMON_MiDevToMhalDev(u16DevId);
    CamOsMemset(&stMhalIsrCallbackCfg, 0, sizeof(stMhalIsrCallbackCfg));
    pDevImplStatus = &g_pImplStatus[u16DevId];
    if (bEnable)
    {
        stMhalIsrCallbackCfg.enType = E_MHAL_AUDIO_INT_CALLBACK_PERIOD_SIZE;
        stMhalIsrCallbackCfg.pParam = pDevImplStatus;
        stMhalIsrCallbackCfg.pFunc  = _MI_AI_IMPL_HwWdmaCb;
        s32Ret                      = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_SetIntCallBackConfig(enMhalDma, &stMhalIsrCallbackCfg);
        stMhalIsrCallbackCfg.enType = E_MHAL_AUDIO_INT_CALLBACK_AI_XRUN;
        stMhalIsrCallbackCfg.pFunc  = _MI_AI_IMPL_DoXrunCb;
        s32Ret |= MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_SetIntCallBackConfig(enMhalDma, &stMhalIsrCallbackCfg);
    }
    else
    {
        stMhalIsrCallbackCfg.enType = E_MHAL_AUDIO_INT_CALLBACK_PERIOD_SIZE;
        s32Ret                      = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_SetIntCallBackConfig(enMhalDma, &stMhalIsrCallbackCfg);
        stMhalIsrCallbackCfg.enType = E_MHAL_AUDIO_INT_CALLBACK_AI_XRUN;
        s32Ret |= MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_SetIntCallBackConfig(enMhalDma, &stMhalIsrCallbackCfg);
    }
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_HwTimerCb(void *pUsrData)
{
    _MI_AI_IMPL_HwWdmaCb(pUsrData);
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_InitTimer(MI_U16 u16DevId)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus = &g_pImplStatus[u16DevId];
    MI_U32                  u32IntervalMs;
    MI_S32                  s32Ret;

    u32IntervalMs = (MI_U64)pDevImplStatus->stDevAttr.u32PeriodSize * 1000 / pDevImplStatus->stDevAttr.enSampleRate;
    u32IntervalMs = u32IntervalMs / pDevImplStatus->u8ChnGrpCnt / 2;
    if (u32IntervalMs == 0)
    {
        u32IntervalMs = 1;
    }
    pDevImplStatus->u64TriggerUs = u32IntervalMs * 1000;
    s32Ret = g_miSysInternalApis.mi_sys_RegisterHwTimer(pDevImplStatus->hDevSysHandle, _MI_AI_IMPL_HwTimerCb, pDevImplStatus, u32IntervalMs, &pDevImplStatus->pHwTimerHandle);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    s32Ret = g_miSysInternalApis.mi_sys_EnableTimer(pDevImplStatus->hDevSysHandle, pDevImplStatus->pHwTimerHandle);
    if (s32Ret != MI_SUCCESS)
    {
        g_miSysInternalApis.mi_sys_UnRegisterHwTimer(pDevImplStatus->hDevSysHandle, pDevImplStatus->pHwTimerHandle);
        pDevImplStatus->pHwTimerHandle = NULL;
    }
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_DeinitTimer(MI_U16 u16DevId)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus = &g_pImplStatus[u16DevId];

    if (pDevImplStatus->pHwTimerHandle != NULL)
    {
        g_miSysInternalApis.mi_sys_DisableTimer(pDevImplStatus->hDevSysHandle, pDevImplStatus->pHwTimerHandle);
        g_miSysInternalApis.mi_sys_UnRegisterHwTimer(pDevImplStatus->hDevSysHandle, pDevImplStatus->pHwTimerHandle);
        pDevImplStatus->pHwTimerHandle = NULL;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_AllocTmpBuffer(MI_U16 u16DevId)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MI_U32                  u32Bytes;

    AI_CHECK_DEV(2217, u16DevId);
    pDevImplStatus                 = &g_pImplStatus[u16DevId];
    u32Bytes                       = _MI_AI_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat);
    pDevImplStatus->u32TmpBufSize  = pDevImplStatus->stDevAttr.u32PeriodSize * pDevImplStatus->u8MhalChnCnt * u32Bytes;
    pDevImplStatus->ps16TmpBufAddr = CamOsMemAlloc(pDevImplStatus->u32TmpBufSize);
    if (pDevImplStatus->ps16TmpBufAddr == NULL)
    {
        DBG_ERR(2227, "MI AI device %d failed to alloc tmp buffer.\n", u16DevId);
        return MI_AI_ERR_NOMEM;
    }
    DBG_INFO(2232, "MI AI device %d alloc tmp buffer successfully, tmp buffer addr[%px].\n", u16DevId, pDevImplStatus->ps16TmpBufAddr);
    CamOsMemset(pDevImplStatus->ps16TmpBufAddr, 0, pDevImplStatus->u32TmpBufSize);
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_FreeTmpBuffer(MI_U16 u16DevId)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;

    AI_CHECK_DEV(2253, u16DevId);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    if (pDevImplStatus->ps16TmpBufAddr != NULL)
    {
        CamOsMemRelease(pDevImplStatus->ps16TmpBufAddr);
        pDevImplStatus->ps16TmpBufAddr = NULL;
        pDevImplStatus->u32TmpBufSize  = 0;
    }
    return MI_SUCCESS;
}

static MI_BOOL _MI_AI_IMPL_CheckIfsAttachToDevice(MI_U16 u16DevId, MI_AI_If_e *aenAiIfs, MI_U8 u8AiIfSize)
{
    MI_U8       u8AttachSlotIdx;
    MI_U8       u8DevSupportIfIdx;
    MI_U8       u8DevSupportIfCnt;
    MI_AI_If_e *pDevSupportIfs;
    MI_BOOL     bFoundIf;

    if (_MI_AI_IMPL_IsNormalDevice(u16DevId))
    {
        pDevSupportIfs    = g_enDev0SupportIfs;
        u8DevSupportIfCnt = sizeof(g_enDev0SupportIfs) / sizeof(g_enDev0SupportIfs[0]);
    }
    else if (u16DevId == MI_AUDIO_PASSTHROUGH_DEV_1)
    {
        pDevSupportIfs    = g_enPassthroughDev1SupportIfs;
        u8DevSupportIfCnt = sizeof(g_enPassthroughDev1SupportIfs) / sizeof(g_enPassthroughDev1SupportIfs[0]);
    }
    else
    {
        DBG_ERR(2294, "Dev%d is not support now !\n", u16DevId);
        return FALSE;
    }
    for (u8AttachSlotIdx = 0; u8AttachSlotIdx < u8AiIfSize; u8AttachSlotIdx++)
    {
        bFoundIf = FALSE;
        for (u8DevSupportIfIdx = 0; u8DevSupportIfIdx < u8DevSupportIfCnt; u8DevSupportIfIdx++)
        {
            if (aenAiIfs[u8AttachSlotIdx] == pDevSupportIfs[u8DevSupportIfIdx])
            {
                bFoundIf = TRUE;
                break;
            }
        }
        if (!bFoundIf)
        {
            return FALSE;
        }
    }
    return TRUE;
}

static MI_S32 _MI_AI_IMPL_GetI2sRxUsingStateFromAttachIf(MI_AI_If_e *aenAiIfs, MI_U8 u8AiIfSize, MI_BOOL *bUseI2sRx, MI_U8 u8I2sSetNum)
{
    MI_U8 u8AiIfIdx;

    AI_CHECK_PTR(2333, aenAiIfs);
    for (u8AiIfIdx = 0; u8AiIfSize > u8AiIfIdx; u8AiIfIdx++)
    {
        switch (aenAiIfs[u8AiIfIdx])
        {
            case E_MI_AI_IF_I2S_A_01 ... E_MI_AI_IF_I2S_A_ef:
                bUseI2sRx[0] = TRUE;
                break;
            case E_MI_AI_IF_I2S_B_01 ... E_MI_AI_IF_I2S_B_ef:
                bUseI2sRx[1] = TRUE;
                break;
            case E_MI_AI_IF_I2S_C_01 ... E_MI_AI_IF_I2S_C_ef:
                bUseI2sRx[2] = TRUE;
                break;
            case E_MI_AI_IF_I2S_D_01 ... E_MI_AI_IF_I2S_D_ef:
                bUseI2sRx[3] = TRUE;
                break;
            default:
                break;
        }
    }
    return MI_SUCCESS;
}

static MI_U32 _MI_AI_IMPL_GetAttachedEchoIfCnt(MI_AI_If_e *aenAiIfs, MI_U8 u8AiIfSize)
{
    MI_U8 u8Cnt = 0;
    MI_U8 i;

    for (i = 0; i < u8AiIfSize; i++)
    {
        if (aenAiIfs[i] == E_MI_AI_IF_ECHO_A)
        {
            u8Cnt++;
        }
    }
    return u8Cnt;
}

static MI_S32 _MI_AI_IMPL_GetChnGrpCntAndEchoAmount(MI_U16 u16DevId, MI_AI_If_e *aenAiIfs, MI_U8 u8AttachIfCnt, MI_U8 *pu8ChnGrpCnt, _MI_AI_Dev_EchoAmount_e *penEchoAmount)
{
    MI_U8 u8EchoIfCnt;
    MI_U8 u8ChnCnt;

    AI_CHECK_DEV(2402, u16DevId);
    AI_CHECK_PTR(2403, aenAiIfs);
    AI_CHECK_PTR(2404, pu8ChnGrpCnt);
    AI_CHECK_PTR(2405, penEchoAmount);
    if (!_MI_AI_IMPL_IsNormalDevice(u16DevId))
    {
        return MI_SUCCESS;
    }
    u8EchoIfCnt = _MI_AI_IMPL_GetAttachedEchoIfCnt(aenAiIfs, u8AttachIfCnt);
    if (u8EchoIfCnt < u8AttachIfCnt && u8EchoIfCnt != 0)
    {
        if (aenAiIfs[u8AttachIfCnt - 1] != E_MI_AI_IF_ECHO_A)
        {
            DBG_ERR(2416, "Echo must be the last interface when using echo.");
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
    }
    u8ChnCnt = MI_AI_COMMON_SoundModeToChannelCount(g_pImplStatus[u16DevId].stDevAttr.enSoundMode);
    if (u8EchoIfCnt == 0)
    {
        if (u8AttachIfCnt * AI_CHN_PER_IF % u8ChnCnt != 0)
        {
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
        *pu8ChnGrpCnt  = u8AttachIfCnt * AI_CHN_PER_IF / u8ChnCnt;
        *penEchoAmount = E_MI_AI_ECHO_NONE;
    }
    else if (u8EchoIfCnt < u8AttachIfCnt)
    {
        if ((u8AttachIfCnt - 1) * AI_CHN_PER_IF % u8ChnCnt != 0)
        {
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
        *pu8ChnGrpCnt  = (u8AttachIfCnt - 1) * AI_CHN_PER_IF / u8ChnCnt;
        *penEchoAmount = E_MI_AI_ECHO_PART;
    }
    else if (u8EchoIfCnt == u8AttachIfCnt)
    {
        if (u8AttachIfCnt * AI_CHN_PER_IF % u8ChnCnt != 0)
        {
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
        *pu8ChnGrpCnt  = u8AttachIfCnt * AI_CHN_PER_IF / u8ChnCnt;
        *penEchoAmount = E_MI_AI_ECHO_ALL;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_CheckI2sAttrBeforeAttach(_MI_AI_DevImplStatus_t *pDevImplStatus, MI_BOOL *bUseI2sRx, MI_U8 u8I2sSetNum)
{
    MI_AUDIO_I2sConfig_t stZeroConfig = {0};
    MI_U16               u16DevId;
    MI_U8                i;

    AI_CHECK_PTR(2475, pDevImplStatus);
    u16DevId = _MI_AI_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    for (i = 0; i < u8I2sSetNum; i++)
    {
        if (bUseI2sRx[i])
        {
            if (CamOsMemcmp(&g_aI2sRxConfig[i].stExteCfg, &stZeroConfig, sizeof(stZeroConfig)) == 0)
            {
                DBG_ERR(2486, "The I2s Rx %c is uninitialized.\n", 'A' + i);
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
            if (pDevImplStatus->stDevAttr.enSampleRate != g_aI2sRxConfig[i].stExteCfg.enSampleRate)
            {
                DBG_ERR(2492, "The sample rate of I2S RX %c[%d] is not match to MI AI device %d[%d].\n", 'A' + i, g_aI2sRxConfig[i].stExteCfg.enSampleRate, u16DevId,
                        pDevImplStatus->stDevAttr.enSampleRate);
                return MI_AI_ERR_NOT_PERM;
            }
        }
    }
    return MI_SUCCESS;
}

static void _MI_AI_IMPL_AddI2sRxRefCnt(MI_BOOL *bUseI2sRx, MI_U8 u8I2sSetNum)
{
    MI_U8 i;

    for (i = 0; i < u8I2sSetNum; i++)
    {
        if (bUseI2sRx[i])
        {
            g_au8I2sRxRefCnt[i]++;
        }
    }
}

static void _MI_AI_IMPL_SubI2sRxRefCnt(MI_BOOL *bUseI2sRx, MI_U8 u8I2sSetNum)
{
    MI_U8 u8I2sRxIdx;

    for (u8I2sRxIdx = 0; u8I2sRxIdx < u8I2sSetNum; u8I2sRxIdx++)
    {
        if (bUseI2sRx[u8I2sRxIdx])
        {
            if (g_au8I2sRxRefCnt[u8I2sRxIdx])
            {
                g_au8I2sRxRefCnt[u8I2sRxIdx]--;
            }
            if (g_au8I2sRxRefCnt[u8I2sRxIdx] == 0)
            {
                CamOsMemset(&g_aI2sRxConfig[u8I2sRxIdx].stExteCfg, 0, sizeof(g_aI2sRxConfig[u8I2sRxIdx].stExteCfg));
                switch (u8I2sRxIdx)
                {
                    case 0:
                        _MI_AI_IMPL_UpdateIfStatus(E_MI_AI_IF_I2S_A_01, E_MI_AI_IF_STATUS_UNINIT, FALSE);
                        break;
                    case 1:
                        _MI_AI_IMPL_UpdateIfStatus(E_MI_AI_IF_I2S_B_01, E_MI_AI_IF_STATUS_UNINIT, FALSE);
                        break;
                    case 2:
                        _MI_AI_IMPL_UpdateIfStatus(E_MI_AI_IF_I2S_C_01, E_MI_AI_IF_STATUS_UNINIT, FALSE);
                        break;
                    case 3:
                        _MI_AI_IMPL_UpdateIfStatus(E_MI_AI_IF_I2S_D_01, E_MI_AI_IF_STATUS_UNINIT, FALSE);
                        break;
                    default:
                        _MI_AI_IMPL_UpdateIfStatus(E_MI_AI_IF_I2S_A_01, E_MI_AI_IF_STATUS_UNINIT, FALSE);
                        break;
                }
            }
        }
    }
}

static MI_BOOL _MI_AI_IMPL_CheckAttachedEchoAndGetIdx(_MI_AI_DevImplStatus_t *pDevImplStatus, MI_U8 *pu8EchoIfSlotIdx)
{
    MI_U8 i;

    for (i = 0; i < AI_MAX_IF_SLOT; i++)
    {
        if (pDevImplStatus->aenAiIfs[i] == E_MI_AI_IF_ECHO_A)
        {
            *pu8EchoIfSlotIdx = i;
            return TRUE;
        }
    }
    return FALSE;
}

static MI_S32 _MI_AI_IMPL_ParseDevAttrFromCfgFile(cJSON *pRootObj, MI_AI_Attr_t *pDevAttr)
{
    cJSON *pDevObj;

    AI_CHECK_PTR(2607, pRootObj);
    pDevObj = MI_COMMON_CJSON_GetObjectItem(pRootObj, "DEV");
    if (pDevObj == NULL)
    {
        DBG_ERR(2614, "Failed to find \"DEV\" node in config file.\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pDevObj, "enFormat") != NULL)
    {
        pDevAttr->enFormat = MI_COMMON_CJSON_GetObjectItem(pDevObj, "enFormat")->valueint;
        AI_CHECK_FORMAT(2621, pDevAttr->enFormat);
    }
    else
    {
        DBG_ERR(2625, "Failed to find \"DEV:enFormat\" in config file.\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pDevObj, "enSoundMode") != NULL)
    {
        pDevAttr->enSoundMode = MI_COMMON_CJSON_GetObjectItem(pDevObj, "enSoundMode")->valueint;
        AI_CHECK_SOUND_MODE(2632, pDevAttr->enSoundMode);
    }
    else
    {
        DBG_ERR(2636, "Failed to find \"DEV:enSoundMode\" in config file.\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pDevObj, "enSampleRate") != NULL)
    {
        pDevAttr->enSampleRate = MI_COMMON_CJSON_GetObjectItem(pDevObj, "enSampleRate")->valueint;
        AI_CHECK_SAMPLE_RATE(2643, pDevAttr->enSampleRate);
    }
    else
    {
        DBG_ERR(2647, "Failed to find \"DEV:enSampleRate\" in config file.\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pDevObj, "u32PeriodSize") != NULL)
    {
        pDevAttr->u32PeriodSize = MI_COMMON_CJSON_GetObjectItem(pDevObj, "u32PeriodSize")->valueint;
        if (pDevAttr->u32PeriodSize == 0)
        {
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
    }
    else
    {
        DBG_ERR(2663, "Failed to find \"DEV:u32PeriodSize\" in config file.\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pDevObj, "bInterleaved") != NULL)
    {
        pDevAttr->bInterleaved = MI_COMMON_CJSON_GetObjectItem(pDevObj, "bInterleaved")->valueint ? TRUE : FALSE;
    }
    else
    {
        DBG_ERR(2675, "Failed to find \"DEV:bInterleaved\" in config file.\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_ParseIfFromCfgFile(cJSON *pRootObj, MI_AI_If_e *aenAiIfs, MI_U8 *pu8AiIfCnt)
{
    cJSON *pDeviceAttrNode;
    MI_U8  u8AiIfIdx;

    AI_CHECK_PTR(2697, pRootObj);
    pDeviceAttrNode = MI_COMMON_CJSON_GetObjectItem(pRootObj, "DEV");
    if (pDeviceAttrNode == NULL)
    {
        DBG_ERR(2703, "Failed to find \"DEV\" node in config file.\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pDeviceAttrNode, "aenAiIfs") != NULL)
    {
        *pu8AiIfCnt = MI_COMMON_CJSON_GetArraySize(MI_COMMON_CJSON_GetObjectItem(pDeviceAttrNode, "aenAiIfs"));
        *pu8AiIfCnt = (*pu8AiIfCnt > AI_MAX_IF_SLOT) ? AI_MAX_IF_SLOT : *pu8AiIfCnt;
        for (u8AiIfIdx = 0; u8AiIfIdx < *pu8AiIfCnt; u8AiIfIdx++)
        {
            if (MI_COMMON_CJSON_GetArrayItem(MI_COMMON_CJSON_GetObjectItem(pDeviceAttrNode, "aenAiIfs"), u8AiIfIdx) != NULL)
            {
                aenAiIfs[u8AiIfIdx] = MI_COMMON_CJSON_GetArrayItem(MI_COMMON_CJSON_GetObjectItem(pDeviceAttrNode, "aenAiIfs"), u8AiIfIdx)->valueint;
            }
        }
    }
    else
    {
        DBG_ERR(2726, "Failed to find \"DEV:aenAiIfs\" in config file.\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_ParseUserMiscInfoFromCfgFile(cJSON *pRootObj, _MI_AI_UserCfgMiscInfo_t *pUserMiscInfo)
{
    cJSON *pMiscObj;

    AI_CHECK_PTR(2743, pRootObj);
    pMiscObj = MI_COMMON_CJSON_GetObjectItem(pRootObj, "MISC");
    if (pMiscObj == NULL)
    {
        DBG_INFO(2749, "Not find \"MISC\" node in config file.\n");
        return MI_SUCCESS;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pMiscObj, "u32UserDmaBufSize") != NULL)
    {
        pUserMiscInfo->u32UserDmaBufSize = MI_COMMON_CJSON_GetObjectItem(pMiscObj, "u32UserDmaBufSize")->valueint;
    }
    else
    {
        DBG_INFO(2759, "Not find \"MISC:u32UserDmaBufSize\" in config file.\n");
        pUserMiscInfo->u32UserDmaBufSize = 0;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_ParseI2sRxAttrFromCfgFile(cJSON *pRootObj, MI_U8 u8I2sRxSetId, MI_AUDIO_I2sConfig_t *pstI2sConfig)
{
    cJSON *pI2sObj;
    char   szNode[16] = {0};

    AI_CHECK_PTR(2779, pRootObj);
    CamOsSnprintf(szNode, sizeof(szNode) - 1, "I2S_%c", 'A' + u8I2sRxSetId);
    pI2sObj = MI_COMMON_CJSON_GetObjectItem(pRootObj, szNode);
    if (pI2sObj == NULL)
    {
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pI2sObj, "enMode") != NULL)
    {
        pstI2sConfig->enMode = MI_COMMON_CJSON_GetObjectItem(pI2sObj, "enMode")->valueint;
    }
    else
    {
        DBG_INFO(2800, "Failed to find \"%s:enMode\" in config file.\n", szNode);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pI2sObj, "enBitWidth") != NULL)
    {
        pstI2sConfig->enBitWidth = MI_COMMON_CJSON_GetObjectItem(pI2sObj, "enBitWidth")->valueint;
    }
    else
    {
        DBG_INFO(2810, "Failed to find \"%s:enBitWidth\" in config file.\n", szNode);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pI2sObj, "enFormat") != NULL)
    {
        pstI2sConfig->enFormat = MI_COMMON_CJSON_GetObjectItem(pI2sObj, "enFormat")->valueint;
    }
    else
    {
        DBG_INFO(2820, "Failed to find \"%s:enFormat\" in config file.\n", szNode);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pI2sObj, "enSampleRate") != NULL)
    {
        pstI2sConfig->enSampleRate = MI_COMMON_CJSON_GetObjectItem(pI2sObj, "enSampleRate")->valueint;
    }
    else
    {
        DBG_INFO(2830, "Failed to find \"%s:enSampleRate\" in config file.\n", szNode);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pI2sObj, "enMclk") != NULL)
    {
        pstI2sConfig->enMclk = MI_COMMON_CJSON_GetObjectItem(pI2sObj, "enMclk")->valueint;
    }
    else
    {
        DBG_INFO(2840, "Failed to find \"%s:enMclk\" in config file.\n", szNode);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pI2sObj, "bSyncClock") != NULL)
    {
        pstI2sConfig->bSyncClock = MI_COMMON_CJSON_GetObjectItem(pI2sObj, "bSyncClock")->valueint ? TRUE : FALSE;
    }
    else
    {
        DBG_INFO(2850, "Failed to find \"%s:bSyncClock\" in config file.\n", szNode);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pI2sObj, "u32TdmSlots") != NULL)
    {
        pstI2sConfig->u32TdmSlots = MI_COMMON_CJSON_GetObjectItem(pI2sObj, "u32TdmSlots")->valueint;
    }
    else
    {
        DBG_INFO(2860, "Failed to find \"%s:u32TdmSlots\" in config file.\n", szNode);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    AI_CHECK_SAMPLE_RATE(2864, pstI2sConfig->enSampleRate);
    AI_CHECK_I2S_MODE(2865, pstI2sConfig->enMode);
    if (pstI2sConfig->enMode >= E_MI_AUDIO_I2S_MODE_TDM_MASTER)
    {
        if (pstI2sConfig->u32TdmSlots != 4 && pstI2sConfig->u32TdmSlots != 8)
        {
            DBG_ERR(2886, "MI AI I2S RX tdm mode only supports 4/8 slots.\n");
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
    }
    AI_CHECK_I2S_BITWIDTH(2891, pstI2sConfig->enBitWidth);
    return MI_SUCCESS;
}

static MI_AI_If_e _MI_AI_IMPL_GetI2sRxIfFromI2sRxSet(MI_U8 u8I2sRxIdx)
{
    switch (u8I2sRxIdx)
    {
        case 1:
            return E_MI_AI_IF_I2S_B_01;
        case 2:
            return E_MI_AI_IF_I2S_C_01;
        case 3:
            return E_MI_AI_IF_I2S_D_01;
        default:
            return E_MI_AI_IF_I2S_A_01;
    }
}

static MI_BOOL _MI_AI_IMPL_IsIfInI2sRxSet(MI_AI_If_e enAiIf, MI_U8 u8I2sRxSetNum)
{
    MI_AI_If_e enFirstIf = _MI_AI_IMPL_GetI2sRxIfFromI2sRxSet(u8I2sRxSetNum);

    return enAiIf >= enFirstIf && enAiIf < enFirstIf + 8;
}

void MI_AI_IMPL_InitGlobalData(void)
{
    MI_U32 u32DevIdx;
    MI_U32 u32ChnGrpIdx;
    MI_U32 u32IfIdx;

    g_stModInfo.bModInit = FALSE;
    if (g_pImplStatus == NULL)
    {
        g_pImplStatus = CamOsMemAlloc(sizeof(*g_pImplStatus) * AI_DEV_STATUS_NUM);
        MI_BUG_ON(3000, g_pImplStatus == NULL);
        CamOsMemset(g_pImplStatus, 0, sizeof(*g_pImplStatus) * AI_DEV_STATUS_NUM);
        for (u32DevIdx = 0; u32DevIdx < AI_DEV_STATUS_NUM; u32DevIdx++)
        {
            g_pImplStatus[u32DevIdx].eDevStatus = E_MI_AI_STATUS_UNINIT;
            CamOsMutexInit(&g_pImplStatus[u32DevIdx].stResourceLock);
            CamOsRwsemInit(&g_pImplStatus[u32DevIdx].stDevApiLock);
            CamOsRwsemInit(&g_pImplStatus[u32DevIdx].stMhalChnFileLock);
            CamOsRwsemInit(&g_pImplStatus[u32DevIdx].stMiChnGrpFileLock);
            for (u32ChnGrpIdx = 0; u32ChnGrpIdx < AI_MAX_CHNGRP_NUM + 1; u32ChnGrpIdx++)
            {
                CamOsRwsemInit(&g_pImplStatus[u32DevIdx].stChnGrpApiLock[u32ChnGrpIdx]);
            }
        }
        for (u32IfIdx = 0; u32IfIdx < E_MI_AI_IF_MAX; u32IfIdx++)
        {
            g_aIfInfo[u32IfIdx].u32AttachMap = 0;
            g_aIfInfo[u32IfIdx].eIfStatus    = E_MI_AI_IF_STATUS_UNINIT;
            switch (u32IfIdx)
            {
                case E_MI_AI_IF_ADC_AB:
                case E_MI_AI_IF_ADC_CD:
                    g_aIfInfo[u32IfIdx].eIfMode     = E_MI_AI_IF_ADC_MODE;
                    g_aIfInfo[u32IfIdx].bTandemDpga = TRUE;
                    break;
                case E_MI_AI_IF_DMIC_A_01:
                case E_MI_AI_IF_DMIC_A_23:
                case E_MI_AI_IF_DMIC_A_45:
                case E_MI_AI_IF_DMIC_A_67:
                    g_aIfInfo[u32IfIdx].eIfMode     = E_MI_AI_IF_DMIC_MODE;
                    g_aIfInfo[u32IfIdx].bTandemDpga = TRUE;
                    break;
                case E_MI_AI_IF_I2S_A_01 ... E_MI_AI_IF_I2S_D_ef:
                    g_aIfInfo[u32IfIdx].eIfMode     = E_MI_AI_IF_I2S_MODE;
                    g_aIfInfo[u32IfIdx].bTandemDpga = FALSE;
                    break;
                default:
                    g_aIfInfo[u32IfIdx].eIfMode     = E_MI_AI_IF_NONE_MODE;
                    g_aIfInfo[u32IfIdx].bTandemDpga = FALSE;
                    break;
            }
        }
    }
    if (gp_stMiAiModRefDbgOpsParam == NULL)
    {
        gp_stMiAiModRefDbgOpsParam = CamOsMemAlloc(sizeof(*gp_stMiAiModRefDbgOpsParam));
        MI_BUG_ON(3048, gp_stMiAiModRefDbgOpsParam == NULL);
        CamOsMemset(gp_stMiAiModRefDbgOpsParam, 0, sizeof(*gp_stMiAiModRefDbgOpsParam));
        gp_stMiAiModRefDbgOpsParam->pIfImplInfo            = &g_aIfInfo;
        gp_stMiAiModRefDbgOpsParam->pI2sRxConfig           = &g_aI2sRxConfig;
        gp_stMiAiModRefDbgOpsParam->pDevImplStatus         = g_pImplStatus;
        gp_stMiAiModRefDbgOpsParam->pstMhalAudioAiDebugApi = MHAL_AUDIO_GetAiDebugApi();
    }
    if (gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps == NULL)
    {
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps = CamOsMemAlloc(sizeof(*gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps));
        MI_BUG_ON(3058, gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps == NULL);
        CamOsMemset(gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps, 0, sizeof(*gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps));
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->IfToStr                 = MI_AI_COMMON_IfToStr;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->MhalGetCurrDataLen      = MI_AI_COMMON_MhalGetCurrDataLen;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->SoundModeToChannelCount = MI_AI_COMMON_SoundModeToChannelCount;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->I2sIfToI2sSet           = MI_AI_COMMON_I2sIfToI2sSet;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->MhalSetIfGain           = MI_AI_COMMON_MhalSetIfGain;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->MhalSetIfMute           = MI_AI_COMMON_MhalSetIfMute;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->MhalDpgaGain            = MI_AI_COMMON_MhalDpgaGain;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->MhalDpgaMute            = MI_AI_COMMON_MhalDpgaMute;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->MhalSineGenStart        = MI_AI_COMMON_MhalSineGenStart;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->MhalSineGenStop         = MI_AI_COMMON_MhalSineGenStop;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->MhalSetI2sRxChSwap      = MI_AI_COMMON_MhalSetI2sRxChSwap;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->MhalSetDmicShareI2sClk  = MI_AI_COMMON_MhalSetDmicShareI2sClk;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->MhalSetMicHpf           = MI_AI_COMMON_MhalSetMicHpf;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->MhalAiAdjustRate        = _MI_AI_IMPL_MhalAdjustSampleRate;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->OpenDumpMiChnFile       = MI_AI_IMPL_OpenDumpMiChnFile;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->CloseDumpMiChnFile      = MI_AI_IMPL_CloseDumpMiChnFile;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->OpenAllDumpMhalChnFile  = MI_AI_IMPL_OpenAllDumpMhalChnFile;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->CloseAllDumpMhalChnFile = MI_AI_IMPL_CloseAllDumpMhalChnFile;
    }
}

void MI_AI_IMPL_DeInitGlobalData(void)
{
    MI_U32 u32DevIdx;
    MI_U32 u32ChnGrpIdx;

    if (g_pImplStatus != NULL)
    {
        for (u32DevIdx = 0; u32DevIdx < AI_DEV_STATUS_NUM; u32DevIdx++)
        {
            CamOsMutexDestroy(&g_pImplStatus[u32DevIdx].stResourceLock);
            CamOsRwsemDeinit(&g_pImplStatus[u32DevIdx].stDevApiLock);
            CamOsRwsemDeinit(&g_pImplStatus[u32DevIdx].stMhalChnFileLock);
            CamOsRwsemDeinit(&g_pImplStatus[u32DevIdx].stMiChnGrpFileLock);
            for (u32ChnGrpIdx = 0; u32ChnGrpIdx < AI_MAX_CHNGRP_NUM + 1; u32ChnGrpIdx++)
            {
                CamOsRwsemDeinit(&g_pImplStatus[u32DevIdx].stChnGrpApiLock[u32ChnGrpIdx]);
            }
        }
        CamOsMemRelease(g_pImplStatus);
        g_pImplStatus = NULL;
    }
    if (gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps != NULL)
    {
        CamOsMemRelease(gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps);
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps = NULL;
    }
    if (gp_stMiAiModRefDbgOpsParam != NULL)
    {
        CamOsMemRelease(gp_stMiAiModRefDbgOpsParam);
        gp_stMiAiModRefDbgOpsParam = NULL;
    }
}

MI_S32 MI_AI_IMPL_Open(MI_U16 u16DevId, MI_AI_Attr_t *pstAttr)
{
    MI_S32                     s32Ret;
    _MI_AI_DevImplStatus_t    *pDevImplStatus;
    _MI_AI_ChnGrpImplStatus_t *pChnGrpImplStatus;
    MI_U32                     u32ChnIdx;

    DBG_ENTER(3143, "Enter %s", __func__);
    AI_CHECK_DEV(3146, u16DevId);
    AI_CHECK_PTR(3147, pstAttr);
    AI_CHECK_FORMAT(3148, pstAttr->enFormat);
    AI_CHECK_SOUND_MODE(3149, pstAttr->enSoundMode);
    AI_CHECK_SAMPLE_RATE(3150, pstAttr->enSampleRate);
    if (pstAttr->u32PeriodSize == 0)
    {
        DBG_ERR(3154, "The period size of MI AI device %d is invalid.\n", u16DevId);
        DBG_EXIT_ERR(3155, "Exit %s", __func__);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevApiLock);
    if (pDevImplStatus->eDevStatus != E_MI_AI_STATUS_UNINIT)
    {
        if (CamOsMemcmp(pstAttr, &pDevImplStatus->stDevAttr, sizeof(*pstAttr)) == 0)
        {
            pDevImplStatus->u8RefCnt++;
            s32Ret = MI_SUCCESS;
            goto RETURN_UNLOCK;
        }
        DBG_ERR(3173, "The status of MI AI device %d is not uninit.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto RETURN_UNLOCK;
    }
    pDevImplStatus->stDevAttr = *pstAttr;
    s32Ret                    = _MI_AI_IMPL_RegisterDevice(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3186, "MI AI device %d failed to register dev.\n", u16DevId);
        goto RETURN_UNLOCK;
    }
    DBG_INFO(3191, "MI AI device %d register dev successfully.\n", u16DevId);
    pDevImplStatus->bUsedDmaInterrupt        = g_bUsedDmaInterrupt;
    pDevImplStatus->eDevStatus               = E_MI_AI_STATUS_OPENED;
    pDevImplStatus->u64ReadDataFromMhalCount = 0;
    pDevImplStatus->u8CurProcessChnGrpIdx    = 0;
    pDevImplStatus->bDumpMhalChnEnable       = FALSE;
    CamOsMemset(pDevImplStatus->astMhalChnFile, 0, sizeof(pDevImplStatus->astMhalChnFile));
    for (u32ChnIdx = 0; u32ChnIdx < AI_MAX_CHNGRP_NUM; u32ChnIdx++)
    {
        pChnGrpImplStatus = &pDevImplStatus->astChnGrpImplStatus[u32ChnIdx];
        CamOsMemset(pChnGrpImplStatus->astMiChnFile, 0, sizeof(pChnGrpImplStatus->astMiChnFile));
        pChnGrpImplStatus->bDumpMiChnEnable = FALSE;
    }
    DBG_INFO(3209, "MI AI device %d open successfully. \n", u16DevId);
    pDevImplStatus->u8RefCnt++;
    CamOsRwsemUpWrite(&pDevImplStatus->stDevApiLock);
    DBG_EXIT_OK(3214, "Exit %s", __func__);
    return MI_SUCCESS;

RETURN_UNLOCK:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevApiLock);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_AttachIf(MI_U16 u16DevId, MI_AI_If_e *aenAiIfs, MI_U8 u8AiIfSize)
{
    MI_S32                  s32Ret;
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MI_BOOL                 bUseI2sRx[AI_I2S_SET_NUM] = {0};
    MI_U8                   u8Idx;

    DBG_ENTER(3239, "Enter %s", __func__);
    AI_CHECK_DEV(3241, u16DevId);
    AI_CHECK_PTR(3242, aenAiIfs);
    if (u8AiIfSize == 0 || u8AiIfSize > AI_MAX_IF_SLOT)
    {
        DBG_ERR(3246, "invalid u8AiIfSize[%d].\n", u8AiIfSize);
        DBG_EXIT_ERR(3247, "Exit %s", __func__);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevApiLock);
    if (pDevImplStatus->eDevStatus == E_MI_AI_STATUS_UNINIT)
    {
        DBG_ERR(3258, "The status of MI AI device %d is not opened.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto ERROR_RETURN;
    }
    if (pDevImplStatus->eDevStatus != E_MI_AI_STATUS_OPENED)
    {
        if (CamOsMemcmp(aenAiIfs, pDevImplStatus->aenAiIfs, u8AiIfSize * sizeof(*aenAiIfs)) == 0)
        {
            s32Ret = MI_SUCCESS;
            goto ERROR_RETURN;
        }
        DBG_ERR(3271, "The status of MI AI device %d is not opened or already attached.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto ERROR_RETURN;
    }
    _MI_AI_IMPL_GetI2sRxUsingStateFromAttachIf(aenAiIfs, u8AiIfSize, bUseI2sRx, AI_I2S_SET_NUM);
    s32Ret = _MI_AI_IMPL_CheckI2sAttrBeforeAttach(pDevImplStatus, bUseI2sRx, AI_I2S_SET_NUM);
    if (s32Ret != MI_SUCCESS)
    {
        goto ERROR_RETURN;
    }
    if (!_MI_AI_IMPL_CheckIfsAttachToDevice(u16DevId, aenAiIfs, u8AiIfSize))
    {
        DBG_ERR(3288, "Dev%d can not support this interface array.\n", u16DevId);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto ERROR_RETURN;
    }
    CamOsMemcpy(pDevImplStatus->aenAiIfs, aenAiIfs, u8AiIfSize * sizeof(*aenAiIfs));
    pDevImplStatus->u8MhalChnCnt = u8AiIfSize * AI_CHN_PER_IF;
    if (pDevImplStatus->u8MhalChnCnt == 6)
    {
        for (u8Idx = pDevImplStatus->u8MhalChnCnt / AI_CHN_PER_IF; u8Idx < AI_MAX_IF_SLOT; u8Idx++)
        {
            pDevImplStatus->aenAiIfs[u8Idx] = E_MI_AI_IF_NONE;
        }
        pDevImplStatus->u8MhalChnCnt = 8;
    }
    s32Ret = _MI_AI_IMPL_GetChnGrpCntAndEchoAmount(u16DevId, aenAiIfs, u8AiIfSize, &pDevImplStatus->u8ChnGrpCnt, &pDevImplStatus->enEchoAmount);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3328, "MI AI device %d get channel group count error!\n", u16DevId);
        goto ERROR_RETURN;
    }
    if (_MI_AI_IMPL_IsNormalDevice(u16DevId))
    {
        CamOsMutexLock(&pDevImplStatus->stResourceLock);
        if (pDevImplStatus->bResume)
        {
            DBG_INFO(3339, "AI Resume Don't need alloc buffer\n");
        }
        else
        {
            s32Ret = _MI_AI_IMPL_AllocDmaBuffer(u16DevId);
        }
        CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3349, "MI AI device %d failed to alloc dma buffer.\n", u16DevId);
            goto ERROR_RETURN;
        }
        DBG_INFO(3352, "MI AI device %d alloc dma buffer successfully.\n", u16DevId);
        CamOsMutexLock(&pDevImplStatus->stResourceLock);
        if (pDevImplStatus->bResume)
        {
            DBG_INFO(3358, "AI Resume Don't need alloc buffer");
        }
        else
        {
            s32Ret = _MI_AI_IMPL_AllocTmpBuffer(u16DevId);
        }
        CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3368, "MI AI device %d failed to alloc tmp buffer.\n", u16DevId);
            goto FREE_DMA_BUF;
        }
        DBG_INFO(3371, "MI AI device %d alloc tmp buffer successfully.\n", u16DevId);
    }
    s32Ret = _MI_AI_IMPL_OpenDma(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3378, "MI AI device %d failed to open dma. \n", u16DevId);
        goto FREE_TMP_BUF;
    }
    s32Ret = _MI_AI_IMPL_AttachDma(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3386, "MI AI device %d failed to attach dma. \n", u16DevId);
        goto CLOSE_DMA;
    }
    _MI_AI_IMPL_AddI2sRxRefCnt(bUseI2sRx, AI_I2S_SET_NUM);
    if (_MI_AI_IMPL_IsNormalDevice(u16DevId))
    {
        if (pDevImplStatus->bUsedDmaInterrupt)
        {
            DBG_INFO(3396, "Used audio IP HW interrupt!\n");
            s32Ret = _MI_AI_IMPL_MhalIsrConfig(u16DevId, TRUE);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(3400, "MI AI device %d failed to config wdma isr. \n", u16DevId);
                goto SUB_I2S_RX_REF_CNT;
            }
        }
        else
        {
            DBG_INFO(3410, "Used HW timer interrupt!\n");
            s32Ret = _MI_AI_IMPL_InitTimer(u16DevId);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(3414, "MI AI device %d failed to init timer. \n", u16DevId);
                goto SUB_I2S_RX_REF_CNT;
            }
        }
    }
    pDevImplStatus->eDevStatus = E_MI_AI_STATUS_ATTACHED;
    _MI_AI_IMPL_UpdateIfAttachStatus(u16DevId, aenAiIfs, u8AiIfSize, TRUE);
    CamOsRwsemUpWrite(&pDevImplStatus->stDevApiLock);
    DBG_EXIT_OK(3424, "Exit %s", __func__);
    return MI_SUCCESS;

SUB_I2S_RX_REF_CNT:
    _MI_AI_IMPL_SubI2sRxRefCnt(bUseI2sRx, AI_I2S_SET_NUM);

CLOSE_DMA:
    MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_Close(MI_AI_COMMON_MiDevToMhalDev(u16DevId));

FREE_TMP_BUF:
    _MI_AI_IMPL_FreeTmpBuffer(u16DevId);

FREE_DMA_BUF:
    _MI_AI_IMPL_FreeDmaBuffer(u16DevId);

ERROR_RETURN:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevApiLock);
    DBG_EXIT_ERR(3447, "Exit %s", __func__);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_Close(MI_U16 u16DevId)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    MI_U8                   u8ChnGrpIdx;
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MI_BOOL                 bUseI2sRx[AI_I2S_SET_NUM] = {0};

    AI_CHECK_DEV(3465, u16DevId);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevApiLock);
    if (pDevImplStatus->eDevStatus == E_MI_AI_STATUS_UNINIT)
    {
        s32Ret = MI_SUCCESS;
        goto ERROR_RETURN;
    }
    pDevImplStatus->u8RefCnt--;
    if (pDevImplStatus->u8RefCnt != 0)
    {
        s32Ret = MI_SUCCESS;
        goto ERROR_RETURN;
    }
    if (_MI_AI_IMPL_IsNormalDevice(u16DevId))
    {
        for (u8ChnGrpIdx = 0; u8ChnGrpIdx < AI_MAX_CHNGRP_NUM; u8ChnGrpIdx++)
        {
            if (pDevImplStatus->astChnGrpImplStatus[u8ChnGrpIdx].u8RefCnt)
            {
                DBG_ERR(3490, "MI AI device %d Chn%d is enabled.\n", u16DevId, u8ChnGrpIdx);
                pDevImplStatus->u8RefCnt++;
                s32Ret = MI_AI_ERR_BUSY;
                goto ERROR_RETURN;
            }
        }
        if (pDevImplStatus->bUsedDmaInterrupt)
        {
            DBG_INFO(3499, "Used audio IP HW interrupt!\n");
            s32Ret = _MI_AI_IMPL_MhalIsrConfig(u16DevId, FALSE);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(3503, "MI AI device %d failed to config wdma isr. \n", u16DevId);
            }
        }
        else
        {
            _MI_AI_IMPL_DeinitTimer(u16DevId);
        }
    }
    CamOsMutexLock(&pDevImplStatus->stResourceLock);
    s32Ret = _MI_AI_IMPL_CloseDma(u16DevId);
    CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3523, "MI AI device %d failed to close dma.\n", u16DevId);
    }
    DBG_INFO(3525, "MI AI device %d close dma successfully.\n", u16DevId);
    if (_MI_AI_IMPL_IsNormalDevice(u16DevId))
    {
        CamOsMutexLock(&pDevImplStatus->stResourceLock);
        s32Ret = _MI_AI_IMPL_FreeTmpBuffer(u16DevId);
        CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3535, "MI AI device %d failed to free tmp buffer.\n", u16DevId);
        }
        DBG_INFO(3537, "MI AI device %d free tmp buffer successfully.\n", u16DevId);
        CamOsMutexLock(&pDevImplStatus->stResourceLock);
        s32Ret = _MI_AI_IMPL_FreeDmaBuffer(u16DevId);
        CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3545, "MI AI device %d failed to free dma buffer.\n", u16DevId);
        }
        DBG_INFO(3547, "MI AI device %d free dma buffer successfully.\n", u16DevId);
    }
    s32Ret = _MI_AI_IMPL_UnRegisterDevice(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3554, "MI AI device %d destroy device error!!!\n", u16DevId);
    }
    DBG_INFO(3556, "MI AI device %d destroy device successfully.\n", u16DevId);
    CamOsRwsemDownWrite(&pDevImplStatus->stMhalChnFileLock);
    if (pDevImplStatus->bDumpMhalChnEnable)
    {
        MI_AI_IMPL_CloseAllDumpMhalChnFile(pDevImplStatus);
        pDevImplStatus->bDumpMhalChnEnable = FALSE;
    }
    CamOsRwsemUpWrite(&pDevImplStatus->stMhalChnFileLock);
    if (AI_IS_ATTACHED(pDevImplStatus->eDevStatus))
    {
        _MI_AI_IMPL_GetI2sRxUsingStateFromAttachIf(pDevImplStatus->aenAiIfs, AI_MAX_IF_SLOT, bUseI2sRx, AI_I2S_SET_NUM);
        _MI_AI_IMPL_SubI2sRxRefCnt(bUseI2sRx, AI_I2S_SET_NUM);
    }
    pDevImplStatus->eDevStatus = E_MI_AI_STATUS_UNINIT;
    _MI_AI_IMPL_UpdateIfAttachStatus(u16DevId, pDevImplStatus->aenAiIfs, AI_MAX_IF_SLOT, FALSE);
    CamOsMemset(pDevImplStatus->astChnGrpImplStatus, 0, sizeof(pDevImplStatus->astChnGrpImplStatus));
    pDevImplStatus->u8CurProcessChnGrpIdx = 0;
    pDevImplStatus->u8MhalChnCnt          = 0;
    pDevImplStatus->u8ChnGrpCnt           = 0;
    CamOsMemset(pDevImplStatus->aenAiIfs, 0, sizeof(pDevImplStatus->aenAiIfs));
    pDevImplStatus->enEchoAmount             = E_MI_AI_ECHO_NONE;
    pDevImplStatus->u32ChnGrpBufSize         = 0;
    pDevImplStatus->u64ReadDataFromMhalCount = 0;
    pDevImplStatus->u64TriggerUs             = 0;
    CamOsMemset(&pDevImplStatus->stLastMonotonicTime, 0, sizeof(pDevImplStatus->stLastMonotonicTime));
    CamOsMemset(&pDevImplStatus->stCurMonotonicTime, 0, sizeof(pDevImplStatus->stCurMonotonicTime));
    CamOsAtomicSet(&pDevImplStatus->u32TriggerIsrCnt, 0);
    CamOsAtomicSet(&pDevImplStatus->u32XrunIsrCnt, 0);

ERROR_RETURN:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevApiLock);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_GetChipDevNum(MI_U8 *pu8ChipDevNum)
{
    *pu8ChipDevNum = AI_MAX_DEV_NUM;
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_GetChnNumOfDev(MI_U16 u16DevId, MI_U8 *pu8ChnNumOfDev)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;

    AI_CHECK_DEV(3625, u16DevId);
    AI_CHECK_PTR(3626, pu8ChnNumOfDev);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    *pu8ChnNumOfDev = pDevImplStatus->u8ChnGrpCnt;
    CamOsRwsemUpRead(&pDevImplStatus->stDevApiLock);
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_GetDevAttr(MI_U16 u16DevId, MI_AI_Attr_t *pstAttr)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret = MI_SUCCESS;

    AI_CHECK_DEV(3650, u16DevId);
    AI_CHECK_PTR(3651, pstAttr);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    if (pDevImplStatus->eDevStatus == E_MI_AI_STATUS_UNINIT)
    {
        DBG_ERR(3658, "The status of MI AI device %d is not opened.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_CONFIG;
        goto exit;
    }
    *pstAttr = pDevImplStatus->stDevAttr;

exit:
    CamOsRwsemUpRead(&pDevImplStatus->stDevApiLock);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_EnableChnGrp(MI_U16 u16DevId, MI_U8 u8ChnGrpId)
{
    _MI_AI_DevImplStatus_t    *pDevImplStatus;
    _MI_AI_ChnGrpImplStatus_t *pChnGrpStatus;
    MI_S32                     s32Ret;

    AI_CHECK_DEV(3686, u16DevId);
    AI_CHECK_CHNGRP(3687, u16DevId, u8ChnGrpId);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    CamOsRwsemDownWrite(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpId]);
    if (!AI_IS_ATTACHED(pDevImplStatus->eDevStatus))
    {
        DBG_ERR(3700, "The status of MI AI device %d is not attached.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto exit;
    }
    pChnGrpStatus = &pDevImplStatus->astChnGrpImplStatus[u8ChnGrpId];
    if (pChnGrpStatus->u8RefCnt)
    {
        pChnGrpStatus->u8RefCnt++;
        s32Ret = MI_SUCCESS;
        goto exit;
    }
    if (pDevImplStatus->eDevStatus == E_MI_AI_STATUS_ATTACHED)
    {
        if (_MI_AI_IMPL_StartDma(u16DevId) != MI_SUCCESS)
        {
            DBG_ERR(3718, "MI AI device %d failed to start dma.\n", u16DevId);
            s32Ret = MI_AI_ERR_BUSY;
            goto exit;
        }
        DBG_INFO(3723, "MI AI device %d start dma successfully.\n", u16DevId);
        pDevImplStatus->eDevStatus               = E_MI_AI_STATUS_STARTED;
        pDevImplStatus->u64ReadDataFromMhalCount = 0;
    }
    s32Ret = g_miSysInternalApis.mi_sys_EnableChannel(pDevImplStatus->hDevSysHandle, u8ChnGrpId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3732, "MI AI device %d Chn%d failed to enable channel.\n", u16DevId, u8ChnGrpId);
        goto exit;
    }
    s32Ret = g_miSysInternalApis.mi_sys_EnableOutputPort(pDevImplStatus->hDevSysHandle, u8ChnGrpId, 0, FALSE);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3740, "MI AI device %d Chn %d failed to enable output port.\n", u16DevId, u8ChnGrpId);
        g_miSysInternalApis.mi_sys_DisableChannel(pDevImplStatus->hDevSysHandle, u8ChnGrpId);
        goto exit;
    }
    pChnGrpStatus->u8RefCnt++;
    pChnGrpStatus->u64ReadTotalFrmCnt = 0;
    pChnGrpStatus->u64BufIndex        = 0;

exit:
    CamOsRwsemUpWrite(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpId]);
    CamOsRwsemUpRead(&pDevImplStatus->stDevApiLock);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_DisableChnGrp(MI_U16 u16DevId, MI_U8 u8ChnGrpId)
{
    _MI_AI_DevImplStatus_t    *pDevImplStatus;
    _MI_AI_ChnGrpImplStatus_t *pChnGrpStatus;
    MI_S32                     s32Ret = MI_SUCCESS;
    MI_U32                      u8DumpFileIdx;

    AI_CHECK_DEV(3773, u16DevId);
    AI_CHECK_CHNGRP(3774, u16DevId, u8ChnGrpId);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    CamOsRwsemDownWrite(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpId]);
    if (!AI_IS_ATTACHED(pDevImplStatus->eDevStatus))
    {
        DBG_ERR(3787, "The status of MI AI device %d is not attached/started.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto exit;
    }
    pChnGrpStatus = &pDevImplStatus->astChnGrpImplStatus[u8ChnGrpId];
    if (pChnGrpStatus->u8RefCnt == 0)
    {
        goto exit;
    }
    pChnGrpStatus->u8RefCnt--;
    if (pChnGrpStatus->u8RefCnt != 0)
    {
        goto exit;
    }
    s32Ret = g_miSysInternalApis.mi_sys_DisableChannel(pDevImplStatus->hDevSysHandle, u8ChnGrpId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3804, "MI AI device %d Chn%d failed to disable channel.\n", u16DevId, u8ChnGrpId);
        goto exit;
    }
    s32Ret = g_miSysInternalApis.mi_sys_DisableOutputPort(pDevImplStatus->hDevSysHandle, u8ChnGrpId, 0, FALSE, 1000);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3810, "MI AI device %d Chn%d failed to disable output port.\n", u16DevId, u8ChnGrpId);
        goto exit;
    }
    CamOsRwsemDownWrite(&pDevImplStatus->stMiChnGrpFileLock);
    if (pChnGrpStatus->bDumpMiChnEnable)
    {
        for (u8DumpFileIdx = 0; u8DumpFileIdx < 8; u8DumpFileIdx++)
        {
            if (pChnGrpStatus->astMiChnFile[u8DumpFileIdx] != NULL)
            {
                CamFsClose(pChnGrpStatus->astMiChnFile[u8DumpFileIdx]);
                pChnGrpStatus->astMiChnFile[u8DumpFileIdx] = NULL;
            }
        }
        pChnGrpStatus->bDumpMiChnEnable = FALSE;
    }
    CamOsRwsemUpWrite(&pDevImplStatus->stMiChnGrpFileLock);

exit:
    CamOsRwsemUpWrite(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpId]);
    CamOsRwsemUpRead(&pDevImplStatus->stDevApiLock);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_SetMute(MI_U16 u16DevId, MI_U8 u8ChnGrpIdx, const MI_BOOL *abMutes, MI_U8 u8MuteSize)
{
    MI_S32                     s32Ret;
    _MI_AI_DevImplStatus_t    *pDevImplStatus;
    _MI_AI_ChnGrpImplStatus_t *pChnGrpImplStatus;
    MI_U8                      u8ChnCntOfChnGrp;
    MI_U8                      u8PhyChnIdx;
    MI_U8                      u8PhyChnStart;
    MI_U8                      u8PhyChnEnd;
    MI_U8                      u8SetChnCnt;
    MI_AI_If_e                 enAiIf;

    AI_CHECK_DEV(3858, u16DevId);
    AI_CHECK_CHNGRP(3874, u16DevId, u8ChnGrpIdx);
    AI_CHECK_PTR(3875, abMutes);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    CamOsRwsemDownWrite(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpIdx]);
    if (!AI_IS_ATTACHED(pDevImplStatus->eDevStatus))
    {
        DBG_ERR(3870, "The status of MI AI device %d is not attached.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto ERROR_RETURN;
    }
    pChnGrpImplStatus = &pDevImplStatus->astChnGrpImplStatus[u8ChnGrpIdx];
    u8ChnCntOfChnGrp  = MI_AI_COMMON_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    u8SetChnCnt       = (u8MuteSize > u8ChnCntOfChnGrp) ? u8ChnCntOfChnGrp : u8MuteSize;
    CamOsMemcpy(pChnGrpImplStatus->abMutes, abMutes, u8SetChnCnt * sizeof(*abMutes));
    u8PhyChnStart = u8ChnGrpIdx * u8ChnCntOfChnGrp;
    u8PhyChnEnd   = u8PhyChnStart + u8SetChnCnt;
    for (u8PhyChnIdx = u8PhyChnStart; u8PhyChnIdx < u8PhyChnEnd; u8PhyChnIdx++)
    {
        enAiIf = pDevImplStatus->aenAiIfs[u8PhyChnIdx / AI_CHN_PER_IF];
        if (g_aIfInfo[enAiIf].bTandemDpga)
        {
            DBG_INFO(3888, "MI_AI_COMMON_MhalDpgaMute dev[%d] u8ChId[%d] bEnable[%d].\n", u16DevId, u8PhyChnIdx, pChnGrpImplStatus->abMutes[u8PhyChnIdx - u8PhyChnStart]);
            s32Ret = MI_AI_COMMON_MhalDpgaMute(u16DevId, u8PhyChnIdx, pChnGrpImplStatus->abMutes[u8PhyChnIdx - u8PhyChnStart]);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(3894, "Dev%d Chn%d MI_AI_COMMON_MhalDpgaMute failed.\n", u16DevId, u8PhyChnIdx);
                DBG_ERR(3895, "MI AI device %d ChnGrp %d Chn %d failed to set mute.\n", u16DevId, u8ChnGrpIdx, u8PhyChnIdx - u8PhyChnStart);
                s32Ret = MI_AI_ERR_BUSY;
                goto ERROR_RETURN;
            }
            DBG_INFO(3900, "MI AI device %d ChnGrp %d Chn %d set mute successfully.\n", u16DevId, u8ChnGrpIdx, u8PhyChnIdx % u8ChnCntOfChnGrp);
        }
    }
    s32Ret = MI_SUCCESS;

ERROR_RETURN:
    CamOsRwsemUpWrite(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpIdx]);
    CamOsRwsemUpRead(&pDevImplStatus->stDevApiLock);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_GetMute(MI_U16 u16DevId, MI_U8 u8ChnGrpIdx, MI_BOOL *abMutes, MI_U8 *pu8MuteSize)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret = MI_SUCCESS;
    MI_U8                   u8ChnCnt;

    AI_CHECK_DEV(3927, u16DevId);
    AI_CHECK_CHNGRP(3928, u16DevId, u8ChnGrpIdx);
    AI_CHECK_PTR(3929, abMutes);
    AI_CHECK_PTR(3930, pu8MuteSize);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    CamOsRwsemDownRead(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpIdx]);
    if (!AI_IS_ATTACHED(pDevImplStatus->eDevStatus))
    {
        DBG_ERR(3942, "The status of MI AI device %d is not attached.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto exit;
    }
    u8ChnCnt     = MI_AI_COMMON_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    *pu8MuteSize = u8ChnCnt;
    CamOsMemcpy(abMutes, pDevImplStatus->astChnGrpImplStatus[u8ChnGrpIdx].abMutes, u8ChnCnt);

exit:
    CamOsRwsemUpRead(&pDevImplStatus->stDevApiLock);
    CamOsRwsemUpRead(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpIdx]);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_SetDpgaGain(MI_U16 u16DevId, MI_U8 u8ChnGrpIdx, const MI_S16 *as16DpgaGain, MI_U8 u8GainSize)
{
    MI_S32                     s32Ret;
    _MI_AI_DevImplStatus_t    *pDevImplStatus;
    _MI_AI_ChnGrpImplStatus_t *pChnGrpImplStatus = NULL;
    MI_U8                      u8ChnCntOfChnGrp  = 0;
    MI_U8                      u8PhyChnIdx;
    MI_U8                      u8PhyChnStart;
    MI_U8                      u8PhyChnEnd;
    MI_U8                      u8SetChnCnt;
    MI_U8                      u8EchoIfSlotIdx = 0;
    MI_AI_If_e                 enAiIf;

    AI_CHECK_DEV(3979, u16DevId);
    AI_CHECK_CHNGRP_OR_ECHO(3980, u16DevId, u8ChnGrpIdx);
    AI_CHECK_PTR(3981, as16DpgaGain);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    if (u8ChnGrpIdx == MI_AI_ECHO_CHN_GROUP_ID)
    {
        CamOsRwsemDownWrite(&pDevImplStatus->stChnGrpApiLock[AI_ECHO_LOCK_IDX]);
    }
    else
    {
        CamOsRwsemDownWrite(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpIdx]);
    }
    if (!AI_IS_ATTACHED(pDevImplStatus->eDevStatus))
    {
        DBG_ERR(4002, "The status of MI AI device %d is not attached.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto ERROR_RETURN;
    }
    if (u8ChnGrpIdx == MI_AI_ECHO_CHN_GROUP_ID)
    {
        if (!_MI_AI_IMPL_CheckAttachedEchoAndGetIdx(pDevImplStatus, &u8EchoIfSlotIdx))
        {
            DBG_ERR(4011, "MI AI device %d does not attach echo.\n", u16DevId);
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            goto ERROR_RETURN;
        }
        u8SetChnCnt = (u8GainSize > AI_ECHO_CHN_NUM) ? AI_ECHO_CHN_NUM : u8GainSize;
    }
    else
    {
        pChnGrpImplStatus = &pDevImplStatus->astChnGrpImplStatus[u8ChnGrpIdx];
        u8ChnCntOfChnGrp  = MI_AI_COMMON_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
        u8SetChnCnt       = (u8GainSize > u8ChnCntOfChnGrp) ? u8ChnCntOfChnGrp : u8GainSize;
    }
    for (u8PhyChnIdx = 0; u8PhyChnIdx < u8SetChnCnt; u8PhyChnIdx++)
    {
        if (as16DpgaGain[u8PhyChnIdx] < AI_MIN_DPGA_GAIN || as16DpgaGain[u8PhyChnIdx] > AI_MAX_DPGA_GAIN)
        {
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            goto ERROR_RETURN;
        }
    }
    if (u8ChnGrpIdx == MI_AI_ECHO_CHN_GROUP_ID)
    {
        CamOsMemcpy(pDevImplStatus->as16EchoDpgaGain, as16DpgaGain, u8SetChnCnt * sizeof(*as16DpgaGain));
        u8PhyChnStart = u8EchoIfSlotIdx * AI_CHN_PER_IF;
        u8PhyChnEnd   = u8PhyChnStart + u8SetChnCnt;
        for (u8PhyChnIdx = u8PhyChnStart; u8PhyChnIdx < u8PhyChnEnd; u8PhyChnIdx++)
        {
            DBG_INFO(4041, "MI_AI_COMMON_MhalDpgaGain dev[%d] u8ChId[%d] s16Gain[%d].\n", u16DevId, u8PhyChnIdx, pDevImplStatus->as16EchoDpgaGain[u8PhyChnIdx - u8PhyChnStart]);
            s32Ret = MI_AI_COMMON_MhalDpgaGain(u16DevId, u8PhyChnIdx, pDevImplStatus->as16EchoDpgaGain[u8PhyChnIdx - u8PhyChnStart]);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_INFO(4047, "Dev%d Chn%d MI_AI_COMMON_MhalDpgaGain failed.\n", u16DevId, u8PhyChnIdx);
                DBG_ERR(4048, "MI AI device %d failed to set echo dpga gain.\n", u16DevId);
                s32Ret = MI_AI_ERR_BUSY;
                goto ERROR_RETURN;
            }
            DBG_INFO(4053, "MI AI device %d set echo dpga gain successfully.\n", u16DevId);
        }
    }
    else
    {
        CamOsMemcpy(pChnGrpImplStatus->as16DpgaGain, as16DpgaGain, u8SetChnCnt * sizeof(*as16DpgaGain));
        u8PhyChnStart = u8ChnGrpIdx * u8ChnCntOfChnGrp;
        u8PhyChnEnd   = u8PhyChnStart + u8SetChnCnt;
        for (u8PhyChnIdx = u8PhyChnStart; u8PhyChnIdx < u8PhyChnEnd; u8PhyChnIdx++)
        {
            enAiIf = pDevImplStatus->aenAiIfs[u8PhyChnIdx / AI_CHN_PER_IF];
            if (g_aIfInfo[enAiIf].bTandemDpga)
            {
                DBG_INFO(4066, "MI_AI_COMMON_MhalDpgaGain dev[%d] u8ChId[%d] s16Gain[%d].\n", u16DevId, u8PhyChnIdx, pChnGrpImplStatus->as16DpgaGain[u8PhyChnIdx - u8PhyChnStart]);
                s32Ret = MI_AI_COMMON_MhalDpgaGain(u16DevId, u8PhyChnIdx, pChnGrpImplStatus->as16DpgaGain[u8PhyChnIdx - u8PhyChnStart]);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(4072, "Dev%d Chn%d MI_AI_COMMON_MhalDpgaGain failed.\n", u16DevId, u8PhyChnIdx);
                    DBG_ERR(4073, "MI AI device %d ChnGrp %d Chn %d failed to set dpga gain.\n", u16DevId, u8ChnGrpIdx, u8PhyChnIdx - u8PhyChnStart);
                    s32Ret = MI_AI_ERR_BUSY;
                    goto ERROR_RETURN;
                }
                DBG_INFO(4078, "MI AI device %d ChnGrp %d Chn %d set dpga gain successfully.\n", u16DevId, u8ChnGrpIdx, u8PhyChnIdx - u8PhyChnStart);
            }
        }
    }
    s32Ret = MI_SUCCESS;

ERROR_RETURN:
    if (u8ChnGrpIdx == MI_AI_ECHO_CHN_GROUP_ID)
    {
        CamOsRwsemUpWrite(&pDevImplStatus->stChnGrpApiLock[AI_ECHO_LOCK_IDX]);
    }
    else
    {
        CamOsRwsemUpWrite(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpIdx]);
    }
    CamOsRwsemUpRead(&pDevImplStatus->stDevApiLock);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_GetDpgaGain(MI_U16 u16DevId, MI_U8 u8ChnGrpIdx, MI_S16 *as16DpgaGain, MI_U8 *pu8GainSize)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret = MI_SUCCESS;
    MI_U8                   u8ChnCnt;

    AI_CHECK_DEV(4116, u16DevId);
    AI_CHECK_CHNGRP_OR_ECHO(4117, u16DevId, u8ChnGrpIdx);
    AI_CHECK_PTR(4118, as16DpgaGain);
    AI_CHECK_PTR(4119, pu8GainSize);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    if (u8ChnGrpIdx == MI_AI_ECHO_CHN_GROUP_ID)
    {
        CamOsRwsemDownRead(&pDevImplStatus->stChnGrpApiLock[AI_ECHO_LOCK_IDX]);
    }
    else
    {
        CamOsRwsemDownRead(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpIdx]);
    }
    if (!AI_IS_ATTACHED(pDevImplStatus->eDevStatus))
    {
        DBG_ERR(4139, "The status of MI AI device %d is not attached.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto exit;
    }
    if (u8ChnGrpIdx == MI_AI_ECHO_CHN_GROUP_ID)
    {
        *pu8GainSize = AI_ECHO_CHN_NUM;
        CamOsMemcpy(as16DpgaGain, pDevImplStatus->as16EchoDpgaGain, sizeof(pDevImplStatus->as16EchoDpgaGain));
    }
    else
    {
        u8ChnCnt     = MI_AI_COMMON_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
        *pu8GainSize = u8ChnCnt;
        CamOsMemcpy(as16DpgaGain, pDevImplStatus->astChnGrpImplStatus[u8ChnGrpIdx].as16DpgaGain, u8ChnCnt * sizeof(*as16DpgaGain));
    }

exit:
    CamOsRwsemUpRead(&pDevImplStatus->stDevApiLock);
    if (u8ChnGrpIdx == MI_AI_ECHO_CHN_GROUP_ID)
    {
        CamOsRwsemUpRead(&pDevImplStatus->stChnGrpApiLock[AI_ECHO_LOCK_IDX]);
    }
    else
    {
        CamOsRwsemUpRead(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpIdx]);
    }
    return s32Ret;
}

MI_S32 MI_AI_IMPL_SetIfGain(MI_AI_If_e enAiIf, MI_S16 s16LeftGain, MI_S16 s16RightGain)
{
    AI_CHECK_IF(4183, enAiIf);
    if (g_aIfInfo[enAiIf].eIfMode == E_MI_AI_IF_ADC_MODE)
    {
        if (s16LeftGain < 0 || s16LeftGain > AI_MAX_AMIC_IF_GAIN || s16RightGain < 0 || s16RightGain > AI_MAX_AMIC_IF_GAIN)
        {
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
    }
    else if (g_aIfInfo[enAiIf].eIfMode == E_MI_AI_IF_DMIC_MODE)
    {
        if (s16LeftGain < 0 || s16LeftGain > AI_MAX_DMIC_IF_GAIN || s16RightGain < 0 || s16RightGain > AI_MAX_DMIC_IF_GAIN)
        {
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
    }
    else
    {
        return MI_SUCCESS;
    }
    DBG_INFO(4201, "MI_AI_COMMON_MhalSetIfGain enAiIf[%d] s16LeftIfGain[%d] s16RightIfGain[%d].\n", enAiIf, s16LeftGain, s16RightGain);
    if (MI_AI_COMMON_MhalSetIfGain(enAiIf, s16LeftGain, s16RightGain) != MI_SUCCESS)
    {
        DBG_ERR(4206, "If[%d] MI_AI_COMMON_MhalSetIfGain failed.\n", enAiIf);
        DBG_ERR(4207, "MI AI device failed to if[%d] gain.\n", enAiIf);
        return MI_AI_ERR_BUSY;
    }
    DBG_INFO(4211, "MI AI device set if[%d] gain successfully.\n", enAiIf);
    g_aIfInfo[enAiIf].stGain.s16LeftGain  = s16LeftGain;
    g_aIfInfo[enAiIf].stGain.s16RightGain = s16RightGain;
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_GetIfGain(MI_AI_If_e enAiIf, MI_S16 *ps16LeftGain, MI_S16 *ps16RightGain)
{
    AI_CHECK_IF(4228, enAiIf);
    AI_CHECK_PTR(4229, ps16LeftGain);
    AI_CHECK_PTR(4230, ps16RightGain);
    *ps16LeftGain  = g_aIfInfo[enAiIf].stGain.s16LeftGain;
    *ps16RightGain = g_aIfInfo[enAiIf].stGain.s16RightGain;
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_SetI2sConfig(MI_AI_If_e enAiIf, MI_AUDIO_I2sConfig_t *pstConfig)
{
    MI_S32              s32Ret;
    MI_S32              s32I2sRxSetId;
    MHAL_AUDIO_I2sCfg_t stI2sConfig;
    MHAL_AI_IF_e        enMhalIf;
    char                ifStr[32];

    AI_CHECK_IF(4252, enAiIf);
    AI_CHECK_I2S_IF(enAiIf);
    AI_CHECK_PTR(4254, pstConfig);
    AI_CHECK_SAMPLE_RATE(4256, pstConfig->enSampleRate);
    AI_CHECK_I2S_MODE(4257, pstConfig->enMode);
    AI_CHECK_I2S_SLOTS(4283, pstConfig);
    AI_CHECK_I2S_FORMAT(4298, pstConfig->enFormat);
    AI_CHECK_I2S_BITWIDTH(4299, pstConfig->enBitWidth);
    AI_CHECK_I2S_MCLK(4300, pstConfig->enMclk);
    s32I2sRxSetId = MI_AI_COMMON_I2sIfToI2sSet(enAiIf);
    if (s32I2sRxSetId == -1)
    {
        DBG_ERR(4305, "MI AI device can not identify this interface[%d].\n", enAiIf);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (pstConfig->enMode <= E_MI_AUDIO_I2S_MODE_I2S_SLAVE)
    {
        pstConfig->u32TdmSlots = 2;
    }
    if (g_au8I2sRxRefCnt[s32I2sRxSetId])
    {
        if (CamOsMemcmp(pstConfig, &g_aI2sRxConfig[s32I2sRxSetId].stExteCfg, sizeof(*pstConfig)) == 0)
        {
            return MI_SUCCESS;
        }
        DBG_ERR(4315, "MI_AI I2S RX %c in use.\n", 'A' + s32I2sRxSetId);
        return MI_AI_ERR_BUSY;
    }
    CamOsMemset(&stI2sConfig, 0, sizeof(stI2sConfig));
    enMhalIf                = MI_AI_COMMON_MiIfToMhalIf(enAiIf);
    stI2sConfig.enMode      = _MI_AI_IMPL_MiI2sModeToMhalI2sMode(pstConfig->enMode);
    stI2sConfig.enWidth     = _MI_AI_IMPL_MiI2sBitWidthToMhalI2sBitWidth(pstConfig->enBitWidth);
    stI2sConfig.enFmt       = _MI_AI_IMPL_MiI2sFormatToMhalI2sFormat(pstConfig->enFormat);
    stI2sConfig.enRate      = _MI_AI_IMPL_MiSampleRateToMhalSampleRate(pstConfig->enSampleRate);
    stI2sConfig.enMck       = _MI_AI_IMPL_MiI2sMclkToMhalI2sMclk(pstConfig->enMclk);
    stI2sConfig.en4WireMode = pstConfig->bSyncClock ? E_MHAL_AUDIO_4WIRE_ON : E_MHAL_AUDIO_4WIRE_OFF;
    stI2sConfig.u16Channels = pstConfig->u32TdmSlots;
    DBG_INFO(4340, "MHAL_AUDIO_AI_If_Setting enAiIf[%d] enMode[%d] enWidth[%d] enFmt[%d] enRate[%d]    enMck[%d] en4WireMode[%d] u16Channels[%d].\n", enMhalIf, stI2sConfig.enMode, stI2sConfig.enWidth,
             stI2sConfig.enFmt, stI2sConfig.enRate, stI2sConfig.enMck, stI2sConfig.en4WireMode, stI2sConfig.u16Channels);
    stI2sConfig.bDetailNeed = g_aI2sRxConfig[s32I2sRxSetId].stInteCfg.bDetailNeed;
    stI2sConfig.bWsFmt      = g_aI2sRxConfig[s32I2sRxSetId].stInteCfg.bWsFmt;
    stI2sConfig.bWsInv      = g_aI2sRxConfig[s32I2sRxSetId].stInteCfg.bWsInv;
    stI2sConfig.nWsWidth    = g_aI2sRxConfig[s32I2sRxSetId].stInteCfg.u8WsWidth;
    stI2sConfig.bBckInv     = g_aI2sRxConfig[s32I2sRxSetId].stInteCfg.bBckInv;
    stI2sConfig.nShortFF    = g_aI2sRxConfig[s32I2sRxSetId].stInteCfg.u8ShortFF;
    DBG_INFO(4352, "MHAL_AUDIO_AI_If_Setting enAiIf[%d] bDetailNeed[%d] bWsFmt[%d] bWsInv[%d] nWsWidth[%d] bBckInv[%d] nShortFF[%d].\n", enMhalIf, stI2sConfig.bDetailNeed, stI2sConfig.bWsFmt,
             stI2sConfig.bWsInv, stI2sConfig.nWsWidth, stI2sConfig.bBckInv, stI2sConfig.nShortFF);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_If_Setting(enMhalIf, &stI2sConfig);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4360, "If[%d] MHAL_AUDIO_AI_If_Setting failed.\n", enMhalIf);
        CamOsMemset(ifStr, 0, sizeof(ifStr));
        MI_AI_COMMON_IfToStr(enAiIf, ifStr, sizeof(ifStr));
        DBG_ERR(4363, "MI AI failed to set config to %s.\n", ifStr);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    g_aI2sRxConfig[s32I2sRxSetId].stExteCfg = *pstConfig;
    _MI_AI_IMPL_UpdateIfStatus(enAiIf, E_MI_AI_IF_STATUS_CONFIGURED, FALSE);
    DBG_INFO(4369, "MI AI device set inf[%d] setting successfully.\n", enAiIf);
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_GetI2sConfig(MI_AI_If_e enAiIf, MI_AUDIO_I2sConfig_t *pstConfig)
{
    MI_S32 s32I2sSet;

    AI_CHECK_IF(4384, enAiIf);
    AI_CHECK_I2S_IF(enAiIf);
    AI_CHECK_PTR(4386, pstConfig);
    s32I2sSet = MI_AI_COMMON_I2sIfToI2sSet(enAiIf);
    if (s32I2sSet == -1)
    {
        DBG_ERR(4391, "MI AI device can not identify this interface[%d].\n", enAiIf);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    *pstConfig = g_aI2sRxConfig[s32I2sSet].stExteCfg;
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_GetChnGrpBufInfo(MI_U16 u16DevId, MI_BOOL *pbInterleaved, MI_AUDIO_Format_e *penFormat, MI_U8 *pu8TotalChnCntOfBuf, MI_U8 *pu8IfChnCntOfBuf, MI_U8 *pu8EchoChnCntOfBuf)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;

    AI_CHECK_DEV(4413, u16DevId);
    AI_CHECK_PTR(4414, pbInterleaved);
    AI_CHECK_PTR(4415, penFormat);
    AI_CHECK_PTR(4416, pu8TotalChnCntOfBuf);
    AI_CHECK_PTR(4417, pu8IfChnCntOfBuf);
    AI_CHECK_PTR(4418, pu8EchoChnCntOfBuf);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    *pbInterleaved = pDevImplStatus->stDevAttr.bInterleaved;
    *penFormat     = pDevImplStatus->stDevAttr.enFormat;
    if (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_NONE)
    {
        *pu8IfChnCntOfBuf = *pu8TotalChnCntOfBuf = MI_AI_COMMON_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
        *pu8EchoChnCntOfBuf                      = 0;
    }
    else if (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART)
    {
        *pu8IfChnCntOfBuf    = MI_AI_COMMON_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
        *pu8EchoChnCntOfBuf  = AI_ECHO_CHN_NUM;
        *pu8TotalChnCntOfBuf = *pu8IfChnCntOfBuf + *pu8EchoChnCntOfBuf;
    }
    else if (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_ALL)
    {
        *pu8EchoChnCntOfBuf  = MI_AI_COMMON_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
        *pu8IfChnCntOfBuf    = 0;
        *pu8TotalChnCntOfBuf = *pu8EchoChnCntOfBuf + *pu8IfChnCntOfBuf;
    }
    CamOsRwsemUpRead(&pDevImplStatus->stDevApiLock);
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_GetChnGrpEnableStatus(MI_U16 u16DevId, MI_U8 u8ChnGrpIdx, MI_BOOL *pbChnGrpEnable)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;

    AI_CHECK_DEV(4462, u16DevId);
    AI_CHECK_CHNGRP(4463, u16DevId, u8ChnGrpIdx);
    AI_CHECK_PTR(4464, pbChnGrpEnable);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    CamOsRwsemDownRead(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpIdx]);
    *pbChnGrpEnable = pDevImplStatus->astChnGrpImplStatus[u8ChnGrpIdx].u8RefCnt ? TRUE : FALSE;
    CamOsRwsemUpRead(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpIdx]);
    CamOsRwsemUpRead(&pDevImplStatus->stDevApiLock);
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_SetIfMute(MI_AI_If_e enAiIf, MI_BOOL bLeftMute, MI_BOOL bRightMute)
{
    MI_S32 s32Ret;

    AI_CHECK_IF(4492, enAiIf);
    DBG_INFO(4494, "MI_AI_COMMON_MhalSetIfMute enAiIf[%d] bLeftEnable[%d] bRightEnable[%d].\n", enAiIf, bLeftMute, bRightMute);
    s32Ret = MI_AI_COMMON_MhalSetIfMute(enAiIf, bLeftMute, bRightMute);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4499, "If[%d] MI_AI_COMMON_MhalSetIfMute failed.\n", enAiIf);
        DBG_ERR(4500, "MI AI device failed to inf mute.\n");
        return MI_AI_ERR_BUSY;
    }
    DBG_INFO(4504, "MI AI device set inf mute successfully.\n");
    g_aIfInfo[enAiIf].stMute.bLeftMute  = bLeftMute;
    g_aIfInfo[enAiIf].stMute.bRightMute = bRightMute;
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_GetIfMute(MI_AI_If_e enAiIf, MI_BOOL *pbLeftMute, MI_BOOL *pbRightMute)
{
    AI_CHECK_IF(4520, enAiIf);
    AI_CHECK_PTR(4521, pbLeftMute);
    AI_CHECK_PTR(4522, pbRightMute);
    *pbLeftMute  = g_aIfInfo[enAiIf].stMute.bLeftMute;
    *pbRightMute = g_aIfInfo[enAiIf].stMute.bRightMute;
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_OpenWithCfgFile(MI_U16 u16DevId, MI_U8 *pu8Path)
{
    MI_S32                   s32Ret;
    MI_AI_Attr_t             stAiAttr = {0};
    MI_BOOL                  abCheckPass[AI_I2S_SET_NUM];
    MI_U8                    u8I2sRxIdx;
    MI_AI_If_e               enAiIf;
    MI_AI_If_e               aenAiIfs[AI_MAX_IF_SLOT]     = {0};
    MI_U8                    u8AiIfCnt                    = 0;
    MI_AUDIO_I2sConfig_t     astI2sConfig[AI_I2S_SET_NUM] = {0};
    cJSON                   *pRoot;
    MI_BOOL                  bUseI2sRx[AI_I2S_SET_NUM] = {0};
    MI_U8                    u8AiIfIdx;
    _MI_AI_UserCfgMiscInfo_t stUserMiscInfo;
    _MI_AI_DevImplStatus_t  *pDevImplStatus;

    AI_CHECK_DEV(4557, u16DevId);
    AI_CHECK_PTR(4558, pu8Path);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    pRoot          = MI_COMMON_CJSON_Load(pu8Path);
    if (pRoot == NULL)
    {
        DBG_ERR(4567, "MI AI device %d failed to load config file[%s].\n", u16DevId, pu8Path);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    s32Ret = _MI_AI_IMPL_ParseDevAttrFromCfgFile(pRoot, &stAiAttr);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4575, "MI AI device %d failed to parse device attr from config file[%s].\n", u16DevId, pu8Path);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto FREE_JSON;
    }
    DBG_INFO(4578, "Dev%d enFormat[%d] enSoundMode[%d] enSampleRate[%d] u32PeriodSize[%d] bInterleaved[%d].\n", u16DevId, stAiAttr.enFormat, stAiAttr.enSoundMode, stAiAttr.enSampleRate,
             stAiAttr.u32PeriodSize, stAiAttr.bInterleaved);
    s32Ret = _MI_AI_IMPL_ParseIfFromCfgFile(pRoot, aenAiIfs, &u8AiIfCnt);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4588, "MI AI device %d failed to find \"DEV:aenAiIfs\" in config file[%s].\n", u16DevId, pu8Path);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto FREE_JSON;
    }
    if (!_MI_AI_IMPL_CheckIfsAttachToDevice(u16DevId, aenAiIfs, u8AiIfCnt))
    {
        DBG_ERR(4596, "MI AI device %d can not support this interface array.\n", u16DevId);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto FREE_JSON;
    }
    for (u8I2sRxIdx = 0; u8I2sRxIdx < AI_MAX_I2S_RX_NUM; u8I2sRxIdx++)
    {
        s32Ret = _MI_AI_IMPL_ParseI2sRxAttrFromCfgFile(pRoot, u8I2sRxIdx, &astI2sConfig[u8I2sRxIdx]);
        if (s32Ret != MI_SUCCESS)
        {
            abCheckPass[u8I2sRxIdx] = FALSE;
        }
        else
        {
            abCheckPass[u8I2sRxIdx] = TRUE;
        }
    }
    CamOsMemset(&stUserMiscInfo, 0, sizeof(stUserMiscInfo));
    s32Ret = _MI_AI_IMPL_ParseUserMiscInfoFromCfgFile(pRoot, &stUserMiscInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4617, "MI AI device %d failed to parser \"MISC:xxx\" in config file[%s].\n", u16DevId, pu8Path);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto FREE_JSON;
    }
    CamOsMemcpy(&pDevImplStatus->stUserCfgMiscInfo, &stUserMiscInfo, sizeof(stUserMiscInfo));
    s32Ret = MI_AI_IMPL_Open(u16DevId, &stAiAttr);
    if (s32Ret != MI_SUCCESS)
    {
        goto FREE_JSON;
    }
    for (u8AiIfIdx = 0; u8AiIfIdx < u8AiIfCnt; u8AiIfIdx++)
    {
        for (u8I2sRxIdx = 0; u8I2sRxIdx < AI_MAX_I2S_RX_NUM; u8I2sRxIdx++)
        {
            if (_MI_AI_IMPL_IsIfInI2sRxSet(aenAiIfs[u8AiIfIdx], u8I2sRxIdx) && abCheckPass[u8I2sRxIdx])
            {
                DBG_INFO(4640, "Dev%d I2sRx[%d] enMode[%d] enBitWidth[%d] enFormat[%d] enSampleRate[%d]                         enMclk[%d] bSyncClock[%d] u32TdmSlots[%d].\n", u16DevId, u8I2sRxIdx,
                         astI2sConfig[u8I2sRxIdx].enMode, astI2sConfig[u8I2sRxIdx].enBitWidth, astI2sConfig[u8I2sRxIdx].enFormat, astI2sConfig[u8I2sRxIdx].enSampleRate,
                         astI2sConfig[u8I2sRxIdx].enMclk, astI2sConfig[u8I2sRxIdx].bSyncClock, astI2sConfig[u8I2sRxIdx].u32TdmSlots);
                bUseI2sRx[u8I2sRxIdx] = TRUE;
            }
        }
    }
    for (u8I2sRxIdx = 0; u8I2sRxIdx < AI_MAX_I2S_RX_NUM; u8I2sRxIdx++)
    {
        if (bUseI2sRx[u8I2sRxIdx])
        {
            enAiIf = _MI_AI_IMPL_GetI2sRxIfFromI2sRxSet(u8I2sRxIdx);
            s32Ret = MI_AI_IMPL_SetI2sConfig(enAiIf, &astI2sConfig[u8I2sRxIdx]);
            if (s32Ret != MI_SUCCESS)
            {
                MI_AI_IMPL_Close(u16DevId);
                goto FREE_JSON;
            }
        }
    }
    s32Ret = MI_AI_IMPL_AttachIf(u16DevId, aenAiIfs, u8AiIfCnt);
    if (s32Ret != MI_SUCCESS)
    {
        MI_AI_IMPL_Close(u16DevId);
    }

FREE_JSON:
    MI_COMMON_CJSON_Delete(pRoot);
    return s32Ret;
}
