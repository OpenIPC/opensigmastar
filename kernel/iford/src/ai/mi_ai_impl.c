#include "common/cjson.h"
#include "common/mi_common_cjson.h"
#include "common/mi_common_modparam.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal.h"
#include "sys/mi_sys_internal_rel.h"
#include "../aio/hal_common/mhal_audio.h"
#include "../aio/hal_common/mhal_audio_common.h"
#include "../aio/hal_common/mhal_audio_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "MsTypes.h"
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_ai_common.h"
#include "mi_ai_datatype.h"
#include "mi_ai_impl.h"
#include "mi_ai_impl_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

#define MI_PRINT_MATCH IS_PRINT_MATCH_ai

#define AI_MAX_DEV_NUM      1
#define AI_DEV_STATUS_NUM   (MI_AUDIO_PASSTHROUGH_DEV_2 + 1)
#define AI_MAX_CHNGRP_NUM   8
#define AI_MAX_IF_SLOT      4
#define AI_CHN_PER_IF       2
#define AI_GRP_CHN_MAX      8 /* entries of abMutes and as16DpgaGain */
#define AI_ECHO_CHN_NUM     2
#define AI_MAX_I2S_RX_NUM   1
#define AI_I2S_SET_NUM      4
#define AI_ECHO_LOCK_IDX    8
#define AI_FILE_PATH_LEN    128
#define AI_FILE_OPEN_FLAGS  (CAM_FS_O_RDWR | CAM_FS_O_CREAT | CAM_FS_O_TRUNC)
#define AI_MIN_DPGA_GAIN    (-508)
#define AI_MAX_DPGA_GAIN    512
#define AI_MAX_AMIC_IF_GAIN 19
#define AI_MAX_DMIC_IF_GAIN 6

#define AI_IS_PASSTHROUGH_DEV(dev) ((dev) >= MI_AUDIO_PASSTHROUGH_DEV_1 && (dev) <= MI_AUDIO_PASSTHROUGH_DEV_2)
#define AI_IS_ATTACHED(status)     ((status) == E_MI_AI_STATUS_ATTACHED || (status) == E_MI_AI_STATUS_STARTED)

#define AI_CHECK_DEV(line, dev)                                                                                      \
    do                                                                                                               \
    {                                                                                                                \
        if ((dev) >= AI_MAX_DEV_NUM && !AI_IS_PASSTHROUGH_DEV(dev))                                                  \
        {                                                                                                            \
            DBG_ERR(line, "[%s:%d] invalid device id[%d], support device id[0, %d].\n", MI_SYS_Proc_FuncName(), line, \
                    dev, AI_MAX_DEV_NUM - 1);                                                                        \
            return MI_AI_ERR_INVALID_DEVID;                                                                          \
        }                                                                                                            \
    } while (0)

#define AI_CHECK_PTR(line, ptr)                                                      \
    do                                                                               \
    {                                                                                \
        if ((ptr) == NULL)                                                           \
        {                                                                            \
            DBG_ERR(line, "[%s:%d] null pointer.\n", MI_SYS_Proc_FuncName(), line);  \
            return MI_AI_ERR_NULL_PTR;                                               \
        }                                                                            \
    } while (0)

#define AI_CHECK_IF(line, aiIf)                                                                      \
    do                                                                                               \
    {                                                                                                \
        if ((aiIf) <= E_MI_AI_IF_NONE || (aiIf) >= E_MI_AI_IF_MAX)                                   \
        {                                                                                            \
            DBG_ERR(line, "[%s:%d] invalid interface[%d].\n", MI_SYS_Proc_FuncName(), line, aiIf);   \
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
        _s32I2sSet = MI_AI_IMPL_I2sIfToI2sSet(aiIf);                                                     \
        if (_s32I2sSet == -1 || _s32I2sSet >= AI_MAX_I2S_RX_NUM)                                         \
        {                                                                                                \
            return MI_AI_ERR_ILLEGAL_PARAM;                                                              \
        }                                                                                                \
    } while (0)

#define AI_CHECK_CHNGRP(line, dev, grp)                                                                               \
    do                                                                                                                \
    {                                                                                                                 \
        if ((grp) >= g_pImplStatus[dev].u8ChnGrpCnt)                                                                  \
        {                                                                                                             \
            DBG_ERR(line, "[%s:%d] invalid channel group id[%d], support device id[0, %d].\n", MI_SYS_Proc_FuncName(), \
                    line, grp, g_pImplStatus[dev].u8ChnGrpCnt - 1);                                                   \
            return MI_AI_ERR_INVALID_CHNGRPID;                                                                        \
        }                                                                                                             \
    } while (0)

#define AI_CHECK_CHNGRP_OR_ECHO(line, dev, grp)                                                          \
    do                                                                                                   \
    {                                                                                                    \
        if ((grp) >= g_pImplStatus[dev].u8ChnGrpCnt && (grp) != MI_AI_ECHO_CHN_GROUP_ID)                 \
        {                                                                                                \
            DBG_ERR(line, "[%s:%d] invalid channel group id[%d], support device id[0, %d] or [%d].\n",   \
                    MI_SYS_Proc_FuncName(), line, grp, g_pImplStatus[dev].u8ChnGrpCnt - 1,               \
                    MI_AI_ECHO_CHN_GROUP_ID);                                                            \
            return MI_AI_ERR_INVALID_CHNGRPID;                                                           \
        }                                                                                                \
    } while (0)

#define AI_CHECK_FORMAT(line, val)                                                                 \
    do                                                                                             \
    {                                                                                              \
        if ((val) != E_MI_AUDIO_FORMAT_PCM_S16_LE)                                                 \
        {                                                                                          \
            DBG_ERR(line, "[%s:%d] invalid format[%d].\n", MI_SYS_Proc_FuncName(), line, val);     \
            return MI_AI_ERR_ILLEGAL_PARAM;                                                        \
        }                                                                                          \
    } while (0)

#define AI_CHECK_SOUND_MODE(line, val)                                                             \
    do                                                                                             \
    {                                                                                              \
        if ((val) != E_MI_AUDIO_SOUND_MODE_MONO                                                    \
            && (val) != E_MI_AUDIO_SOUND_MODE_STEREO                                               \
            && (val) != E_MI_AUDIO_SOUND_MODE_4CH                                                  \
            && (val) != E_MI_AUDIO_SOUND_MODE_6CH                                                  \
            && (val) != E_MI_AUDIO_SOUND_MODE_8CH                                                  \
            && (val) != E_MI_AUDIO_SOUND_MODE_10CH                                                 \
            && (val) != E_MI_AUDIO_SOUND_MODE_12CH                                                 \
            && (val) != E_MI_AUDIO_SOUND_MODE_14CH                                                 \
            && (val) != E_MI_AUDIO_SOUND_MODE_16CH)                                                \
        {                                                                                          \
            DBG_ERR(line, "[%s:%d] invalid sound mode[%d].\n", MI_SYS_Proc_FuncName(), line, val); \
            return MI_AI_ERR_ILLEGAL_PARAM;                                                        \
        }                                                                                          \
    } while (0)

#define AI_CHECK_SAMPLE_RATE(line, val)                                                                                              \
    do                                                                                                                               \
    {                                                                                                                                \
        if ((val) != E_MI_AUDIO_SAMPLE_RATE_8000                                                                                     \
            && (val) != E_MI_AUDIO_SAMPLE_RATE_16000                                                                                 \
            && (val) != E_MI_AUDIO_SAMPLE_RATE_32000                                                                                 \
            && (val) != E_MI_AUDIO_SAMPLE_RATE_48000                                                                                 \
            && (val) != E_MI_AUDIO_SAMPLE_RATE_96000                                                                                 \
            && (val) != E_MI_AUDIO_SAMPLE_RATE_192000)                                                                               \
        {                                                                                                                            \
            DBG_ERR(line, "[%s:%d] invalid sample rate[%d], only support 8/16/32/48/96/192K.\n", MI_SYS_Proc_FuncName(), line, val); \
            return MI_AI_ERR_ILLEGAL_PARAM;                                                                                          \
        }                                                                                                                            \
    } while (0)

#define AI_CHECK_I2S_MODE(line, val)                                                                                 \
    do                                                                                                               \
    {                                                                                                                \
        if ((val) > E_MI_AUDIO_I2S_MODE_TDM_SLAVE)                                                                   \
        {                                                                                                            \
            DBG_ERR(line,                                                                                            \
                    "[%s:%d] invalid I2s format enum value[%d], only supports "                                      \
                    "i2s-master/i2s-slave/tdm-master/tdm-slave mode.\n",                                             \
                    MI_SYS_Proc_FuncName(), line, val);                                                              \
            return MI_AI_ERR_ILLEGAL_PARAM;                                                                          \
        }                                                                                                            \
    } while (0)

#define AI_CHECK_I2S_SLOTS(line, cfg)                                                  \
    do                                                                                 \
    {                                                                                  \
        if ((cfg)->enMode >= E_MI_AUDIO_I2S_MODE_TDM_MASTER && (cfg)->u32TdmSlots != 1 \
            && (cfg)->u32TdmSlots != 4 && (cfg)->u32TdmSlots != 8)                     \
        {                                                                              \
            DBG_ERR(line, "MI AI I2S RX tdm mode only supports 1/4/8 slots.\n");       \
            return MI_AI_ERR_ILLEGAL_PARAM;                                            \
        }                                                                              \
    } while (0)

#define AI_CHECK_I2S_FORMAT(line, val)                                                                               \
    do                                                                                                               \
    {                                                                                                                \
        if ((val) > E_MI_AUDIO_I2S_FMT_LEFT_JUSTIFY_MSB)                                                             \
        {                                                                                                            \
            DBG_ERR(line, "[%s:%d] invalid I2s format enum value[%d], only support I2S-MSB/LEFT-JUSTIFY-MSB.\n",     \
                    MI_SYS_Proc_FuncName(), line, val);                                                              \
            return MI_AI_ERR_ILLEGAL_PARAM;                                                                          \
        }                                                                                                            \
    } while (0)

#define AI_CHECK_I2S_BITWIDTH(line, val)                                                                 \
    do                                                                                                   \
    {                                                                                                    \
        if ((val) > E_MI_AUDIO_BIT_WIDTH_32)                                                             \
        {                                                                                                \
            DBG_ERR(line, "[%s:%d] invalid I2s bit width enum value[%d], only support 16/32bit.\n",      \
                    MI_SYS_Proc_FuncName(), line, val);                                                  \
            return MI_AI_ERR_ILLEGAL_PARAM;                                                              \
        }                                                                                                \
    } while (0)

#define AI_CHECK_I2S_MCLK(line, val)                                                                        \
    do                                                                                                      \
    {                                                                                                       \
        if ((val) > E_MI_AUDIO_I2S_MCLK_76_8M)                                                              \
        {                                                                                                   \
            DBG_ERR(line, "[%s:%d] invalid I2s mclk enum value[%d].\n", MI_SYS_Proc_FuncName(), line, val); \
            return MI_AI_ERR_ILLEGAL_PARAM;                                                                 \
        }                                                                                                   \
    } while (0)

#define AI_CHECK_RANGE(line, ptr, base, size) \
    MI_BUG_ON(line, (void *)(ptr) < (void *)(base)); \
    MI_BUG_ON(line, (void *)(ptr) >= (void *)((MI_U8 *)(base) + (size)))

MI_BOOL IS_PRINT_MATCH_ai(int level, const char *file, const char *func);

CamProcEntry_t *MI_DEVICE_GetSelfDir_ai(void);

static MI_AI_If_e g_enDev0SupportIfs[] = {
    E_MI_AI_IF_ADC_AB,
    E_MI_AI_IF_DMIC_A_01,
    E_MI_AI_IF_I2S_A_01,
    E_MI_AI_IF_I2S_A_23,
    E_MI_AI_IF_I2S_A_45,
    E_MI_AI_IF_I2S_A_67,
    E_MI_AI_IF_ECHO_A,
};
static MI_AI_If_e *g_pDevSupportIfsArray[] = {
    g_enDev0SupportIfs,
};
static MI_U8 g_aU8DevSupportIfCnt[] = {
    sizeof(g_enDev0SupportIfs) / sizeof(g_enDev0SupportIfs[0]),
};

static MI_AI_If_e g_enPassthroughDev1SupportIfs[] = {
    E_MI_AI_IF_ADC_AB,
    E_MI_AI_IF_DMIC_A_01,
    E_MI_AI_IF_I2S_A_01,
    E_MI_AI_IF_I2S_A_23,
    E_MI_AI_IF_I2S_A_45,
    E_MI_AI_IF_I2S_A_67,
};
static MI_AI_If_e *g_pPassthroughDevSupportIfsArray[] = {
    g_enPassthroughDev1SupportIfs,
};
static MI_U8 g_aU8PassthroughDevSupportIfCnt[] = {
    sizeof(g_enPassthroughDev1SupportIfs) / sizeof(g_enPassthroughDev1SupportIfs[0]),
};

char *g_aIfMapToStr[41] = {
    "NONE",     "ADC_AB",   "ADC_CD",   "DMIC_A_01", "DMIC_A_23", "I2S_A_01", "I2S_A_23", "I2S_A_45", "I2S_A_67",
    "I2S_A_89", "I2S_A_ab", "I2S_A_cd", "I2S_A_ef",  "I2S_B_01",  "I2S_B_23", "I2S_B_45", "I2S_B_67", "I2S_B_89",
    "I2S_B_ab", "I2S_B_cd", "I2S_B_ef", "I2S_C_01",  "I2S_C_23",  "I2S_C_45", "I2S_C_67", "I2S_C_89", "I2S_C_ab",
    "I2S_C_cd", "I2S_C_ef", "I2S_D_01", "I2S_D_23",  "I2S_D_45",  "I2S_D_67", "I2S_D_89", "I2S_D_ab", "I2S_D_cd",
    "I2S_D_ef", "ECHO",     "HDMI",     "DMIC_A_45", "NONE",
};

MHAL_AI_IF_e g_aMiIfMapToMhalIf[41] = {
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

static int              DmaBufferSize;
static int              ThreadPriority = 98;
static MI_BOOL          bUsedDmaInterrupt = TRUE;
static _MI_AI_ModInfo_t g_stModInfo;
static MI_U32           u32ArraySize;
static MI_U32           TriggerIntervalMs[AI_MAX_DEV_NUM];

static _MI_AI_DevImplStatus_t *g_pImplStatus;
static _MI_AI_IMPL_IfInfo_t    g_aIfInfo[41];
static _MI_AUDIO_I2sInfo_t     g_aI2sRxConfig[AI_I2S_SET_NUM];
static MI_U8                   g_au8I2sRxRefCnt[AI_I2S_SET_NUM];

_MI_AI_ModRefOpsParam_t *gp_stMiAiModRefDbgOpsParam;

static MI_BOOL _MI_AI_IMPL_IsNormalDevice(MI_U16 u16DevId);
static MI_S32  _MI_AI_IMPL_DeinitTimer(MI_U16 u16DevId);

static MI_U32 _MI_AI_IMPL_FormatToBytes(MI_AUDIO_Format_e enFormat)
{
    MI_BUG_ON(75, enFormat != E_MI_AUDIO_FORMAT_PCM_S16_LE);
    return sizeof(MI_S16);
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
    enAiDma = _MI_AI_IMPL_MiDevToMhalDev(u16DevId);
    DBG_INFO(103, "MHAL_AUDIO_AI_IsXrun enAiDma[%d].\n", enAiDma);
    if (MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_IsXrun(enAiDma))
    {
        DBG_INFO(106, "MHAL_AUDIO_AI_Start enAiDma[%d].\n", enAiDma);
        if (MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_Start(enAiDma) != MI_SUCCESS)
        {
            DBG_ERR(110, "enAiDma[%d] MHAL_AUDIO_AI_Start failed.\n", enAiDma);
        }
        DBG_WRN(112, "MI AI device%d XRUN!!!\n", u16DevId);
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
    MI_SYS_Proc_BugOn(140);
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

static MHAL_AUDIO_BitWidth_e _MI_AI_IMPL_MiI2sBitWidthToMhalI2sBitWidth(MI_AUDIO_I2sBitWidth_e enBitWidth)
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

static inline MI_S32 _MI_AI_IMPL_UpdateIfStatus(MI_AI_If_e enAiIf, _MI_AI_IMPL_IfStatus_e eIfStatus, MI_BOOL bSetIfAlone)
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
            DBG_ERR(356, "This interface[%d] is not support !\n", enAiIf);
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

    AI_CHECK_PTR(372, aenAiIfs);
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

    AI_CHECK_PTR(406, pDevImplStatus);
    AI_CHECK_PTR(407, dumpPath);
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
        }
    }
    return MI_AI_ERR_BUSY;
}

MI_S32 MI_AI_IMPL_CloseAllDumpMhalChnFile(_MI_AI_DevImplStatus_t *const pDevImplStatus)
{
    MI_U8 i;

    AI_CHECK_PTR(457, pDevImplStatus);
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

    AI_CHECK_PTR(500, pDevImplStatus);
    AI_CHECK_PTR(501, dumpPath);
    u16DevId = _MI_AI_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    if (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART)
    {
        u8ChnCnt = MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode) + AI_ECHO_CHN_NUM;
    }
    else
    {
        u8ChnCnt = MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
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
    for (i = 0; i < pDevImplStatus->u8MhalChnCnt; i++)
    {
        if (pDevImplStatus->astChnGrpImplStatus[s8ChnGrpId].astMiChnFile[i] != NULL)
        {
            CamFsClose(pDevImplStatus->astChnGrpImplStatus[s8ChnGrpId].astMiChnFile[i]);
        }
    }
    return MI_AI_ERR_BUSY;
}

MI_S32 MI_AI_IMPL_CloseDumpMiChnFile(_MI_AI_DevImplStatus_t *const pDevImplStatus, MI_S8 s8ChnGrpId)
{
    MI_U8 u8ChnCnt;
    MI_U8 i;

    AI_CHECK_PTR(567, pDevImplStatus);
    if (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART)
    {
        u8ChnCnt = MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode) + AI_ECHO_CHN_NUM;
    }
    else
    {
        u8ChnCnt = MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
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
    MI_U32 u32TotalChn;
    MI_U32 u32LenPerChn;
    MI_U32 u32Bytes;
    MI_U32 u32Frames;
    MI_U32 u32ChnCnt;
    MI_U32 i;
    MI_U32 j;
    MI_S16 *ps16Echo;

    MI_BUG_ON(619, pDevImplStatus == NULL);
    MI_BUG_ON(620, ps16Buf == NULL);
    MI_BUG_ON(621, u32Len == 0);
    MI_BUG_ON(622, u32ChnGrpId >= pDevImplStatus->u8ChnGrpCnt);
    if (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART)
    {
        u32TotalChn = MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode) + AI_ECHO_CHN_NUM;
    }
    else
    {
        u32TotalChn = MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    }
    u32LenPerChn = u32Len / u32TotalChn;
    u32Bytes     = _MI_AI_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat);
    u32Frames    = u32LenPerChn / u32Bytes;
    u32ChnCnt    = MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    for (i = 0; i < u32ChnCnt; i++)
    {
        for (j = 0; j < u32Frames; j++)
        {
            CamFsWrite(pDevImplStatus->astChnGrpImplStatus[u32ChnGrpId].astMiChnFile[i], ps16Buf + i + j * u32ChnCnt, u32Bytes);
        }
    }
    if (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART)
    {
        ps16Echo = (MI_S16 *)((MI_U8 *)ps16Buf + u32LenPerChn * u32ChnCnt);
        for (j = 0; j < u32Frames; j++)
        {
            CamFsWrite(pDevImplStatus->astChnGrpImplStatus[u32ChnGrpId].astMiChnFile[u32ChnCnt], ps16Echo + j * AI_ECHO_CHN_NUM, u32Bytes);
        }
        for (j = 0; j < u32Frames; j++)
        {
            CamFsWrite(pDevImplStatus->astChnGrpImplStatus[u32ChnGrpId].astMiChnFile[u32ChnCnt + 1], ps16Echo + j * AI_ECHO_CHN_NUM + 1, u32Bytes);
        }
    }
}

static void _MI_AI_IMPL_DumpMiChnDataNotInterleaveInKernel(_MI_AI_DevImplStatus_t *pDevImplStatus, MI_U32 u32ChnGrpId, MI_S16 *ps16Buf, MI_U32 u32Len)
{
    MI_U32 u32TotalChn;
    MI_U32 u32LenPerChn;
    MI_U32 u32ChnCnt;
    MI_U32 i;

    MI_BUG_ON(687, pDevImplStatus == NULL);
    MI_BUG_ON(688, ps16Buf == NULL);
    MI_BUG_ON(689, u32Len == 0);
    MI_BUG_ON(690, u32ChnGrpId >= pDevImplStatus->u8ChnGrpCnt);
    if (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART)
    {
        u32TotalChn = MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode) + AI_ECHO_CHN_NUM;
    }
    else
    {
        u32TotalChn = MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    }
    u32LenPerChn = u32Len / u32TotalChn;
    u32ChnCnt    = MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    for (i = 0; i < u32ChnCnt; i++)
    {
        CamFsWrite(pDevImplStatus->astChnGrpImplStatus[u32ChnGrpId].astMiChnFile[i], (MI_U8 *)ps16Buf + i * u32LenPerChn, u32LenPerChn);
    }
    if (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART)
    {
        CamFsWrite(pDevImplStatus->astChnGrpImplStatus[u32ChnGrpId].astMiChnFile[u32ChnCnt], (MI_U8 *)ps16Buf + u32ChnCnt * u32LenPerChn, u32LenPerChn);
        CamFsWrite(pDevImplStatus->astChnGrpImplStatus[u32ChnGrpId].astMiChnFile[u32ChnCnt + 1], (MI_U8 *)ps16Buf + u32ChnCnt * u32LenPerChn + u32LenPerChn, u32LenPerChn);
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
    MI_BUG_ON(917, pDevImplStatus == NULL);
    MI_BUG_ON(918, ps16Buf == NULL);
    MI_BUG_ON(919, u32Len == 0);
    MI_BUG_ON(920, u32ChnGrpId >= pDevImplStatus->u8ChnGrpCnt);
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
    MI_U32 u32Bytes  = _MI_AI_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat);
    MI_U32 u32ChnCnt = pDevImplStatus->u8MhalChnCnt;
    MI_U32 u32Frames = u32Len / u32ChnCnt / u32Bytes;
    MI_U32 i;
    MI_U32 j;

    for (i = 0; i < u32Frames; i++)
    {
        for (j = 0; j < u32ChnCnt; j++)
        {
            CamFsWrite(pDevImplStatus->astMhalChnFile[j], ps16Buf + i * u32ChnCnt + j, u32Bytes);
        }
    }
}

static void _MI_AI_IMPL_DumpMhalChnDataInterleave(_MI_AI_DevImplStatus_t *pDevImplStatus, MI_S16 *ps16Buf, MI_U32 u32Len)
{
    _MI_AI_IMPL_DumpMhalChnDataInterleaveInKernel(pDevImplStatus, ps16Buf, u32Len);
}

static MI_S32 _MI_AI_IMPL_DumpMhalChnData(_MI_AI_DevImplStatus_t *pDevImplStatus, MI_S16 *ps16Buf, MI_U32 u32Len)
{
    MI_BUG_ON(1129, pDevImplStatus == NULL);
    MI_BUG_ON(1130, ps16Buf == NULL);
    MI_BUG_ON(1131, u32Len == 0);
    _MI_AI_IMPL_DumpMhalChnDataInterleave(pDevImplStatus, ps16Buf, u32Len);
    return MI_SUCCESS;
}

static void _MI_AI_CopyDataToSysBuffer(const _MI_AI_DevImplStatus_t *const pDevImplStatus, MI_U8 u8ChnGrpId, void *const pSysBufVirAddr, MI_U32 u32BufSize)
{
    MI_U32  u32Bytes   = _MI_AI_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat);
    MI_U32  u32EchoChn = pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART ? AI_ECHO_CHN_NUM : 0;
    MI_U32  u32ChnCnt  = MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    MI_U32  u32LenPerChn;
    MI_U32  u32Frames;
    MI_U32  i;
    MI_U32  j;
    MI_S16 *ps16Src;
    MI_S16 *ps16Dst;

    u32LenPerChn = u32BufSize / (u32EchoChn + u32ChnCnt);
    u32Frames    = u32LenPerChn / u32Bytes;
    if (pDevImplStatus->stDevAttr.bInterleaved)
    {
        for (i = 0; i < u32Frames; i++)
        {
            ps16Src = pDevImplStatus->ps16TmpBufAddr + i * pDevImplStatus->u8MhalChnCnt + u8ChnGrpId * u32ChnCnt;
            AI_CHECK_RANGE(1192, ps16Src, pDevImplStatus->ps16TmpBufAddr, pDevImplStatus->u32TmpBufSize);
            ps16Dst = (MI_S16 *)pSysBufVirAddr + i * u32ChnCnt;
            AI_CHECK_RANGE(1194, ps16Dst, pSysBufVirAddr, u32BufSize);
            CamOsMemcpy(ps16Dst, ps16Src, u32ChnCnt * u32Bytes);
        }
    }
    else
    {
        for (i = 0; i < u32Frames; i++)
        {
            for (j = 0; j < u32ChnCnt; j++)
            {
                ps16Src = pDevImplStatus->ps16TmpBufAddr + i * pDevImplStatus->u8MhalChnCnt + u8ChnGrpId * u32ChnCnt + j;
                AI_CHECK_RANGE(1212, ps16Src, pDevImplStatus->ps16TmpBufAddr, pDevImplStatus->u32TmpBufSize);
                ps16Dst = (MI_S16 *)pSysBufVirAddr + i + j * u32Frames;
                AI_CHECK_RANGE(1215, ps16Dst, pSysBufVirAddr, u32BufSize);
                *ps16Dst = *ps16Src;
            }
        }
    }
    if (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART)
    {
        if (pDevImplStatus->stDevAttr.bInterleaved)
        {
            for (i = 0; i < u32Frames; i++)
            {
                ps16Src = pDevImplStatus->ps16TmpBufAddr + i * pDevImplStatus->u8MhalChnCnt + (pDevImplStatus->u8MhalChnCnt / AI_CHN_PER_IF - 1) * AI_CHN_PER_IF;
                AI_CHECK_RANGE(1232, ps16Src, pDevImplStatus->ps16TmpBufAddr, pDevImplStatus->u32TmpBufSize);
                ps16Dst = (MI_S16 *)((MI_U8 *)pSysBufVirAddr + u32LenPerChn * u32ChnCnt + i * AI_ECHO_CHN_NUM * u32Bytes);
                AI_CHECK_RANGE(1235, ps16Dst, pSysBufVirAddr, u32BufSize);
                CamOsMemcpy(ps16Dst, ps16Src, AI_ECHO_CHN_NUM * u32Bytes);
            }
        }
        else
        {
            for (i = 0; i < u32Frames; i++)
            {
                for (j = 0; j < AI_ECHO_CHN_NUM; j++)
                {
                    ps16Src = pDevImplStatus->ps16TmpBufAddr + i * pDevImplStatus->u8MhalChnCnt + j + (pDevImplStatus->u8MhalChnCnt / AI_CHN_PER_IF - 1) * AI_CHN_PER_IF;
                    AI_CHECK_RANGE(1257, ps16Src, pDevImplStatus->ps16TmpBufAddr, pDevImplStatus->u32TmpBufSize);
                    ps16Dst = (MI_S16 *)pSysBufVirAddr + u32Frames * u32ChnCnt + i + j * u32Frames;
                    AI_CHECK_RANGE(1260, ps16Dst, pSysBufVirAddr, u32BufSize);
                    *ps16Dst = *ps16Src;
                }
            }
        }
    }
}

static mi_sys_TaskStatus_e _MI_AI_IMPL_EnqueueAsyncOutputTaskCb(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    _MI_AI_DevImplStatus_t    *pDevImplStatus = (_MI_AI_DevImplStatus_t *)pUsrData;
    _MI_AI_ChnGrpImplStatus_t *pChnGrpStatus;
    mi_sys_TaskStatus_e        eStatus;
    MI_U16                     u16DevId = _MI_AI_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    MI_U8                      u8ChnGrpId;

    if (pstOutputTask == NULL)
    {
        DBG_INFO(1286, "MI AI device %d pstOutputTask = NULL.\n", u16DevId);
        return E_MI_SYS_TASK_RETRY_LATER;
    }
    if (pstOutputTask->pastOutputPortBufInfo[0] == NULL)
    {
        DBG_INFO(1292, "MI AI device %d pastOutputPortBufInfo = NULL.\n", u16DevId);
        return E_MI_SYS_TASK_DROP;
    }
    u8ChnGrpId    = pstOutputTask->u16ChnId;
    pChnGrpStatus = &pDevImplStatus->astChnGrpImplStatus[u8ChnGrpId];
    if (pChnGrpStatus->u8RefCnt == 0)
    {
        DBG_INFO(1300, "MI AI device %d Channel group %d has not enable.\n", u16DevId, u8ChnGrpId);
        return E_MI_SYS_TASK_DROP;
    }
    if (pDevImplStatus->eDevStatus != E_MI_AI_STATUS_STARTED)
    {
        DBG_INFO(1306, "MI AI device %d has not start dma.\n", u16DevId);
        return E_MI_SYS_TASK_DROP;
    }
    CamOsMutexLock(&pDevImplStatus->stResourceLock);
    if (pDevImplStatus->ps16TmpBufAddr == NULL)
    {
        DBG_INFO(1315, "MI AI device %d has not attached interface.\n", u16DevId);
        eStatus = E_MI_SYS_TASK_DROP;
        goto exit;
    }
    pChnGrpStatus->u64ReadTotalFrmCnt++;
    pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u64SeqNum = pChnGrpStatus->u64BufIndex++;
    _MI_AI_CopyDataToSysBuffer(pDevImplStatus, u8ChnGrpId, pstOutputTask->pastOutputPortBufInfo[0]->stRawData.pVirAddr,
                               pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u32BufSize);
    CamOsRwsemDownWrite(&pDevImplStatus->stMiChnGrpFileLock);
    if (pChnGrpStatus->bDumpMiChnEnable == TRUE)
    {
        _MI_AI_IMPL_DumpMiChnData(pDevImplStatus, u8ChnGrpId, pstOutputTask->pastOutputPortBufInfo[0]->stRawData.pVirAddr,
                                  pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u32BufSize);
    }
    CamOsRwsemUpWrite(&pDevImplStatus->stMiChnGrpFileLock);
    pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u32ContentSize = pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u32BufSize;
    DBG_INFO(1342, "MI AI device %d Chn group %d the current buffer Pts:[%llu].\n", u16DevId, u8ChnGrpId, pDevImplStatus->u64BufPts);
    pstOutputTask->pastOutputPortBufInfo[0]->u64Pts = pDevImplStatus->u64BufPts;
    eStatus                                         = E_MI_SYS_TASK_DONE;

exit:
    CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
    return eStatus;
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
    _MI_AI_DevImplStatus_t *pDevImplStatus = (_MI_AI_DevImplStatus_t *)pUsrData;
    MI_U16                  u16DevId       = _MI_AI_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    MHAL_AI_Dma_e           enAiDma;
    MI_U32                  u32Bytes;
    MI_U32                  u32ReadSize;
    MI_U32                  u32DmaAvailableSize;
    MI_U32                  u32EchoChn;
    MI_U64                  u64CurPts;
    MI_U64                  u64DelayUs;
    MI_S32                  s32Ret;
    MI_U8                   u8ChnGrpId;

    if (pDevImplStatus->eDevStatus != E_MI_AI_STATUS_STARTED)
    {
        DBG_INFO(1402, "MI AI device %d has not enable dma.\n", u16DevId);
        return E_MI_ERR_NOT_ENABLE;
    }
    u32Bytes = _MI_AI_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat);
    CamOsMutexLock(&pDevImplStatus->stResourceLock);
    if (pDevImplStatus->ps16TmpBufAddr == NULL)
    {
        DBG_INFO(1412, "MI AI device %d has not init tmp buffer.\n", u16DevId);
        s32Ret = E_MI_ERR_NOT_ENABLE;
        goto exit;
    }
    do
    {
        if (!_MI_AI_IMPL_HasChnGrpEnable(pDevImplStatus))
        {
            DBG_INFO(1422, "MI AI device %d does not has any enabled channel group.\n", u16DevId);
            s32Ret = E_MI_ERR_NOT_ENABLE;
            goto exit;
        }
        u8ChnGrpId = pDevImplStatus->u8CurProcessChnGrpIdx;
        MI_BUG_ON(1428, u8ChnGrpId >= pDevImplStatus->u8ChnGrpCnt);
        if (u8ChnGrpId == 0)
        {
            u32ReadSize = pDevImplStatus->stDevAttr.u32PeriodSize * pDevImplStatus->u8MhalChnCnt * u32Bytes;
            MI_BUG_ON(1434, u32ReadSize > pDevImplStatus->u32TmpBufSize);
            _MI_AI_IMPL_CheckDevXrun(u16DevId);
            s32Ret = MI_AI_IMPL_MhalGetCurrDataLen(u16DevId, &u32DmaAvailableSize);
            DBG_INFO(1440, "MI_AI_IMPL_MhalGetCurrDataLen dev[%d] len[%d].\n", u16DevId, u32DmaAvailableSize);
            if (s32Ret != MI_SUCCESS || u32DmaAvailableSize == 0)
            {
                _MI_AI_IMPL_CheckDevXrun(u16DevId);
                DBG_INFO(1444, "MI AI device %d the result of MHAL_AUDIO_GetPcmInCurrDataLen may be XRUN!\ns32Ret[%d], u32DmaAvailableSize[%d]\n", u16DevId, s32Ret, u32DmaAvailableSize);
                s32Ret = E_MI_ERR_CHN_NO_CONTENT;
                goto exit;
            }
            if (u32DmaAvailableSize < u32ReadSize)
            {
                DBG_INFO(1456, "MI AI device %d dma available data size is not enough.\nu32DmaAvailableSize[%d], u32ReadSize[%d]\n", u16DevId, u32DmaAvailableSize, u32ReadSize);
                s32Ret = E_MI_ERR_CHN_NO_CONTENT;
                goto exit;
            }
            u64DelayUs = (MI_U64)(u32DmaAvailableSize - u32ReadSize) * 1000000;
            u64DelayUs = u64DelayUs / u32Bytes;
            u64DelayUs = u64DelayUs / pDevImplStatus->u8MhalChnCnt;
            u64DelayUs = u64DelayUs / pDevImplStatus->stDevAttr.enSampleRate;
            g_mi_sys_internal_apis.mi_sys_GetCurPts(&u64CurPts);
            pDevImplStatus->u64BufPts = u64CurPts - u64DelayUs;
            _MI_AI_IMPL_CheckDevXrun(u16DevId);
            enAiDma = _MI_AI_IMPL_MiDevToMhalDev(u16DevId);
            DBG_INFO(1475, "MHAL_AUDIO_AI_Read_Data enAiDma[%d] pRdBuffer[%p] u32Size[%d].\n", enAiDma, pDevImplStatus->ps16TmpBufAddr, u32ReadSize);
            s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_Read_Data(enAiDma, pDevImplStatus->ps16TmpBufAddr, u32ReadSize);
            if (s32Ret < 0)
            {
                _MI_AI_IMPL_CheckDevXrun(u16DevId);
                DBG_WRN(1481, "MI AI device %d failed to call MHAL_AUDIO_ReadDataIn, error[%d].\n", u16DevId, s32Ret);
                s32Ret = E_MI_ERR_CHN_NO_CONTENT;
                goto exit;
            }
            pDevImplStatus->u64ReadDataFromMhalCount++;
            CamOsRwsemDownWrite(&pDevImplStatus->stMhalChnFileLock);
            if (pDevImplStatus->bDumpMhalChnEnable == TRUE)
            {
                _MI_AI_IMPL_DumpMhalChnData(pDevImplStatus, pDevImplStatus->ps16TmpBufAddr, u32ReadSize);
            }
            CamOsRwsemUpWrite(&pDevImplStatus->stMhalChnFileLock);
            u32EchoChn                       = pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART ? AI_ECHO_CHN_NUM : 0;
            pDevImplStatus->u32ChnGrpBufSize = u32ReadSize / pDevImplStatus->u8MhalChnCnt * (MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode) + u32EchoChn);
        }
        pDevImplStatus->u8CurProcessChnGrpIdx++;
        if (pDevImplStatus->u8CurProcessChnGrpIdx >= pDevImplStatus->u8ChnGrpCnt)
        {
            pDevImplStatus->u8CurProcessChnGrpIdx = 0;
        }
    } while (pDevImplStatus->astChnGrpImplStatus[u8ChnGrpId].u8RefCnt == 0);
    pstOutBufConfig->u16ChnId                                             = u8ChnGrpId;
    pstOutBufConfig->bNeedAllocOutputBuf[0]                               = TRUE;
    pstOutBufConfig->astOutputPortPerfBufConfig[0].eBufType               = E_MI_SYS_BUFDATA_RAW;
    pstOutBufConfig->astOutputPortPerfBufConfig[0].u32Flags               = MI_SYS_MAP_VA;
    pstOutBufConfig->astOutputPortPerfBufConfig[0].stRawCfg.u32Size       = pDevImplStatus->u32ChnGrpBufSize;
    pstOutBufConfig->astOutputPortPerfBufConfig[0].u64TargetPts           = MI_SYS_INVALID_PTS;
    s32Ret                                                                = MI_SUCCESS;

exit:
    CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
    return s32Ret;
}

MI_S32 _MI_AI_IMPL_Suspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_Suspend();
    return MI_SUCCESS;
}

MI_S32 _MI_AI_IMPL_Resume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus = (_MI_AI_DevImplStatus_t *)pUsrData;
    MI_U16                  u16DevId       = _MI_AI_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    MI_U8                   u8ChnGrpId;
    MI_U8                   i;
    MI_AI_If_e              enAiIf;

    MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_Resume();
    if (pDevImplStatus->eDevStatus == E_MI_AI_STATUS_STARTED)
    {
        pDevImplStatus->eDevStatus = E_MI_AI_STATUS_OPENED;
        pDevImplStatus->bResume    = TRUE;
        MI_AI_IMPL_AttachIf(u16DevId, pDevImplStatus->aenAiIfs, pDevImplStatus->u8ChnGrpCnt);
        for (u8ChnGrpId = 0; u8ChnGrpId < pDevImplStatus->u8ChnGrpCnt; u8ChnGrpId++)
        {
            for (i = 0; i < AI_MAX_IF_SLOT; i++)
            {
                enAiIf = pDevImplStatus->aenAiIfs[i];
                if (enAiIf == E_MI_AI_IF_NONE)
                {
                    continue;
                }
                if (enAiIf == E_MI_AI_IF_ECHO_A)
                {
                    MI_AI_IMPL_SetDpgaGain(u16DevId, MI_AI_ECHO_CHN_GROUP_ID, pDevImplStatus->as16EchoDpgaGain, AI_ECHO_CHN_NUM);
                }
                else
                {
                    MI_AI_IMPL_SetIfGain(enAiIf, g_aIfInfo[enAiIf].stGain.s16LeftGain, g_aIfInfo[enAiIf].stGain.s16RightGain);
                    MI_AI_IMPL_SetDpgaGain(u16DevId, u8ChnGrpId, pDevImplStatus->astChnGrpImplStatus[i].as16DpgaGain + i,
                                           MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode));
                }
                pDevImplStatus->astChnGrpImplStatus[u8ChnGrpId].u8RefCnt = 0;
                MI_AI_IMPL_EnableChnGrp(u16DevId, u8ChnGrpId);
            }
        }
    }
    pDevImplStatus->bResume = FALSE;
    return MI_SUCCESS;
}

static MI_BOOL _MI_AI_IMPL_IsNormalDevice(MI_U16 u16DevId)
{
    return !AI_IS_PASSTHROUGH_DEV(u16DevId);
}

static MI_S32 _MI_AI_IMPL_RegisterDevice(MI_U16 u16DevId)
{
    mi_sys_ModuleDevInfo_t *pstModuleDevInfo;
    MI_SYS_DRV_HANDLE       hDevSysHandle;
    MI_S32                  s32Ret = MI_SUCCESS;

    AI_CHECK_DEV(1629, u16DevId);
    pstModuleDevInfo = CamOsMemAlloc(sizeof(*pstModuleDevInfo));
    if (pstModuleDevInfo == NULL)
    {
        DBG_ERR(1634, "MI AI device %d failed to alloc memory for mi_sys_ModuleDevInfo_t.\n", u16DevId);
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
    pstModuleDevInfo->u8ThreadPriority = ThreadPriority;
    MI_BUG_ON(1657, gp_stMiAiModRefDbgOpsParam == NULL);
    MI_BUG_ON(1658, gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps == NULL);
    hDevSysHandle = g_mi_sys_internal_apis.mi_sys_RegisterDev(pstModuleDevInfo, &g_pImplStatus[u16DevId], gp_stMiAiModRefDbgOpsParam, MI_DEVICE_GetSelfDir_ai());
    if (hDevSysHandle == NULL)
    {
        DBG_ERR(1669, "MI AI device %d fail to register dev.\n", u16DevId);
        s32Ret = MI_AI_ERR_BUSY;
    }
    else
    {
        g_pImplStatus[u16DevId].hDevSysHandle = hDevSysHandle;
    }
    CamOsMemRelease(pstModuleDevInfo);
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_UnRegisterDevice(MI_U16 u16DevId)
{
    MI_S32 s32Ret;

    AI_CHECK_DEV(1696, u16DevId);
    s32Ret = g_mi_sys_internal_apis.mi_sys_UnRegisterDev(g_pImplStatus[u16DevId].hDevSysHandle);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1702, "MI AI device %d fail to unregister dev.\n", u16DevId);
        return s32Ret;
    }
    g_pImplStatus[u16DevId].hDevSysHandle = NULL;
    return s32Ret;
}

MI_BOOL _MI_AI_IMPL_AllDeviceIsClosed(void)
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
    MI_U8 i;

    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_AI", "bUsedDmaInterrupt", E_MI_MODPARAMTYPE_MI_BOOL, &bUsedDmaInterrupt);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_AI", "ThreadPriority", E_MI_MODPARAMTYPE_MI_S32, &ThreadPriority);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_AI", "DmaBufferSize", E_MI_MODPARAMTYPE_MI_S32, &DmaBufferSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_AI", "TriggerIntervalMs", E_MI_MODPARAMTYPE_MI_U32, sizeof(TriggerIntervalMs), TriggerIntervalMs, &u32ArraySize);
    MI_BUG_ON(1738, u32ArraySize > AI_MAX_DEV_NUM);
    if (u32ArraySize == 0)
    {
        CamOsMemset(TriggerIntervalMs, 0, sizeof(TriggerIntervalMs));
    }
    CamOsPrintf("\x01"
                "7\x1b[1;32m\n---------- start dump AI module para info ----------\n\x1b[0m");
    CamOsPrintf("\x01"
                "7\x1b[1;32mDmaBufferSize:%dK\x1b[0m",
                DmaBufferSize);
    CamOsPrintf("\x01"
                "7\x1b[1;32mThreadPriority:%d\x1b[0m",
                ThreadPriority);
    CamOsPrintf("\x01"
                "7\x1b[1;32mbUsedDmaInterrupt:%s\x1b[0m",
                bUsedDmaInterrupt ? "TRUE" : "FALSE");
    for (i = 0; i < u32ArraySize; i++)
    {
        CamOsPrintf("\x01"
                    "7\x1b[1;32mDev[%d] TriggerIntervalMs:%d\x1b[0m",
                    i, TriggerIntervalMs[i]);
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
            DBG_INFO(1770, "MI_AI call MHAL_AUDIO_Init successfully.\n");
        }
        else
        {
            DBG_ERR(1774, "MI_AI failed to call MHAL_AUDIO_Init.\n");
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
        if (s32Ret == MI_SUCCESS)
        {
            g_stModInfo.bModInit = FALSE;
            DBG_INFO(1796, "MI_AI call MHAL_AUDIO_DeInit successfully.\n");
        }
        else
        {
            DBG_ERR(1800, "MI_AI call failed to call MHAL_AUDIO_DeInit.\n");
        }
    }
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_AllocDmaBuffer(MI_U16 u16DevId)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MI_U32                  u32Bytes;
    MI_U32                  u32Size;
    MI_S32                  s32Ret;
    MI_U8                   szName[64];

    AI_CHECK_DEV(1849, u16DevId);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    u32Bytes       = _MI_AI_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat);
    if (DmaBufferSize != 0 && (DmaBufferSize & 3) == 0)
    {
        DBG_INFO(1857, "MI AI device %d use dma buffer size from customer!!!\n", u16DevId);
        DBG_INFO(1858, "MI AI device %d dma Buffer Size:%uk\n", u16DevId, DmaBufferSize);
        pDevImplStatus->u32DmaBufSize = DmaBufferSize * 1024;
    }
    else if (pDevImplStatus->stUserCfgMiscInfo.u32UserDmaBufSize != 0 && (pDevImplStatus->stUserCfgMiscInfo.u32UserDmaBufSize & 3) == 0)
    {
        DBG_INFO(1865, "MI AI device %d use dma buffer size from ini config !!!\n", u16DevId);
        DBG_INFO(1866, "MI AI device %d dma Buffer Size:%uk\n", u16DevId, pDevImplStatus->stUserCfgMiscInfo.u32UserDmaBufSize);
        pDevImplStatus->u32DmaBufSize = pDevImplStatus->stUserCfgMiscInfo.u32UserDmaBufSize * 1024;
    }
    else
    {
        DBG_INFO(1873, "MI AI device %d use dma buffer size from SDK setting!!!\n", u16DevId);
        u32Size = pDevImplStatus->stDevAttr.u32PeriodSize * u32Bytes * pDevImplStatus->u8MhalChnCnt * 16;
        if (u32Size <= 64 * 1024)
        {
            u32Size = 64 * 1024;
        }
        else if (u32Size <= 128 * 1024)
        {
            u32Size = 128 * 1024;
        }
        else if (u32Size < 256 * 1024)
        {
            u32Size = 256 * 1024;
        }
        pDevImplStatus->u32DmaBufSize = u32Size;
    }
    CamOsMemset(szName, 0, sizeof(szName));
    CamOsSnprintf((char *)szName, sizeof(szName) - 1, "ai-Dev%d-dma", u16DevId);
    s32Ret = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc(pDevImplStatus->hDevSysHandle, 0, NULL, szName, pDevImplStatus->u32DmaBufSize, &pDevImplStatus->u64DmaBufPhyAddr, FALSE);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1898, "MI AI device %d failed to alloc sys private device channel heap!!!\n", u16DevId);
        return s32Ret;
    }
    DBG_INFO(1902, "MI AI device %d alloc dma buffer by mi_sys_PrivateDevChnHeapAlloc, phy addr[%lld] len[%d].\n", u16DevId, pDevImplStatus->u64DmaBufPhyAddr, pDevImplStatus->u32DmaBufSize);
    pDevImplStatus->pDmaBufVirAddr = g_mi_sys_internal_apis.mi_sys_Vmap(pDevImplStatus->u64DmaBufPhyAddr, pDevImplStatus->u32DmaBufSize, FALSE);
    if (pDevImplStatus->pDmaBufVirAddr == NULL)
    {
        DBG_ERR(1911, "MI AI device %d failed to vmap alloc buffer!!!\n", u16DevId);
        g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree(pDevImplStatus->hDevSysHandle, 0, pDevImplStatus->u64DmaBufPhyAddr);
        return MI_AI_ERR_NOMEM;
    }
    DBG_INFO(1916, "MI AI device %d dma buffer addr, phy addr[%llu] vir addr[%px].\n", u16DevId, pDevImplStatus->u64DmaBufPhyAddr, pDevImplStatus->pDmaBufVirAddr);
    CamOsMemset(pDevImplStatus->pDmaBufVirAddr, 0, pDevImplStatus->u32DmaBufSize);
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_FreeDmaBuffer(MI_U16 u16DevId)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret = MI_SUCCESS;

    AI_CHECK_DEV(1940, u16DevId);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    if (pDevImplStatus->pDmaBufVirAddr != NULL)
    {
        g_mi_sys_internal_apis.mi_sys_UnVmap(pDevImplStatus->pDmaBufVirAddr);
        pDevImplStatus->pDmaBufVirAddr = NULL;
    }
    if (pDevImplStatus->u64DmaBufPhyAddr != 0)
    {
        s32Ret = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree(pDevImplStatus->hDevSysHandle, 0, pDevImplStatus->u64DmaBufPhyAddr);
        if (s32Ret == MI_SUCCESS)
        {
            DBG_INFO(1954, "MI_AI call mi_sys_PrivateDevChnHeapFree successfully.\n");
        }
        else
        {
            DBG_ERR(1958, "MI_AI call failed to call mi_sys_PrivateDevChnHeapFree.\n");
        }
        pDevImplStatus->u64DmaBufPhyAddr = 0;
        pDevImplStatus->u32DmaBufSize    = 0;
    }
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_OpenDma(MI_U16 u16DevId)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MHAL_AUDIO_PcmCfg_t     stPcmCfg;
    MHAL_AI_Dma_e           enAiDma;
    MI_U32                  u32Bytes;
    MI_U64                  u64Us;
    MI_S32                  s32Ret;

    AI_CHECK_DEV(1983, u16DevId);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsMutexLock(&pDevImplStatus->stResourceLock);
    enAiDma  = _MI_AI_IMPL_MiDevToMhalDev(u16DevId);
    u32Bytes = _MI_AI_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat);
    CamOsMemset(&stPcmCfg, 0, sizeof(stPcmCfg));
    stPcmCfg.enRate = _MI_AI_IMPL_MiSampleRateToMhalSampleRate(pDevImplStatus->stDevAttr.enSampleRate);
    if (stPcmCfg.enRate == E_MHAL_AUDIO_RATE_96K || stPcmCfg.enRate == E_MHAL_AUDIO_RATE_192K)
    {
        stPcmCfg.enRate = E_MHAL_AUDIO_RATE_48K;
    }
    stPcmCfg.enWidth     = _MI_AI_IMPL_MiFormatToMhalBitWidth(pDevImplStatus->stDevAttr.enFormat);
    stPcmCfg.u16Channels = pDevImplStatus->u8MhalChnCnt;
    if (_MI_AI_IMPL_IsNormalDevice(u16DevId))
    {
        stPcmCfg.bInterleaved  = TRUE;
        stPcmCfg.pu8DmaArea    = pDevImplStatus->pDmaBufVirAddr;
        stPcmCfg.phyDmaAddr    = pDevImplStatus->u64DmaBufPhyAddr;
        stPcmCfg.u32BufferSize = pDevImplStatus->u32DmaBufSize;
        stPcmCfg.u32PeriodSize = u32Bytes * pDevImplStatus->stDevAttr.u32PeriodSize * stPcmCfg.u16Channels;
        if (pDevImplStatus->bUsedDmaInterrupt)
        {
            if (stPcmCfg.u32PeriodSize > 64)
            {
                stPcmCfg.u32PeriodSize = stPcmCfg.u32PeriodSize / 64 * 64;
            }
            else
            {
                stPcmCfg.u32PeriodSize = 64;
            }
        }
        stPcmCfg.u8IsOnlyEvenCh        = FALSE;
        pDevImplStatus->u32TriggerSize = stPcmCfg.u32PeriodSize;
        u64Us                          = (MI_U64)stPcmCfg.u32PeriodSize * 1000000;
        u64Us                          = u64Us / pDevImplStatus->stDevAttr.enSampleRate;
        u64Us                          = u64Us / u32Bytes;
        u64Us                          = u64Us / stPcmCfg.u16Channels;
        pDevImplStatus->u64TriggerUs   = u64Us;
    }
    DBG_INFO(2033,
             "MHAL_AUDIO_AI_Config enAiDma[%d] enRate[%d] enWidth[%d] u16Channels[%d]\n    bInterleaved[%d] pu8DmaArea[%p] phyDmaAddr[0x%llx] u32BufferSize[%d] u32PeriodSize[%d]\n    u8IsOnlyEvenCh[%d] enChMode[%d].\n",
             enAiDma, stPcmCfg.enRate, stPcmCfg.enWidth, stPcmCfg.u16Channels, stPcmCfg.bInterleaved, stPcmCfg.pu8DmaArea, stPcmCfg.phyDmaAddr, stPcmCfg.u32BufferSize, stPcmCfg.u32PeriodSize,
             stPcmCfg.u8IsOnlyEvenCh, stPcmCfg.enChMode);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_Config(enAiDma, &stPcmCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2044, "MI AI device %d failed to call MHAL_AUDIO_AI_Config.\n", u16DevId);
        goto exit;
    }
    DBG_INFO(2049, "MI AI device %d call MHAL_AUDIO_AI_Config successfully.\n", u16DevId);
    DBG_INFO(2053, "MHAL_AUDIO_AI_Open enAiDma[%d].\n", enAiDma);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_Open(enAiDma);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2057, "MI AI device %d failed to call MHAL_AUDIO_AI_Open.\n", u16DevId);
        goto exit;
    }
    DBG_INFO(2062, "MI AI device %d call MHAL_AUDIO_AI_Open successfully.\n", u16DevId);

exit:
    CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_AttachDma(MI_U16 u16DevId)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MHAL_AI_Attach_t        stAttach;
    MHAL_AI_Dma_e           enAiDma;
    MI_S32                  s32Ret;
    MI_U8                   i;

    AI_CHECK_DEV(2084, u16DevId);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    enAiDma        = _MI_AI_IMPL_MiDevToMhalDev(u16DevId);
    CamOsMutexLock(&pDevImplStatus->stResourceLock);
    CamOsMemset(&stAttach, 0, sizeof(stAttach));
    stAttach.enAiDma = enAiDma;
    for (i = 0; i < E_MHAL_AI_DMA_CH_SLOT_TOTAL; i++)
    {
        if (i < pDevImplStatus->u8MhalChnCnt / AI_CHN_PER_IF)
        {
            stAttach.aenAiIf[i] = _MI_AI_IMPL_MiIfToMhalIf(pDevImplStatus->aenAiIfs[i]);
        }
        else
        {
            stAttach.aenAiIf[i] = E_MHAL_AI_IF_NONE;
        }
    }
    DBG_INFO(2107, "MHAL_AUDIO_AI_Attach enAiDma[%d].\n", stAttach.enAiDma);
    for (i = 0; i < E_MHAL_AI_DMA_CH_SLOT_TOTAL; i++)
    {
        DBG_INFO(2110, "aenAiIf[%d] = %d.\n", i, stAttach.aenAiIf[i]);
    }
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_Attach(&stAttach);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2116, "MI AI device %d failed to call MHAL_AUDIO_AI_Attach.\n", u16DevId);
        goto exit;
    }
    DBG_INFO(2121, "MI AI device %d call MHAL_AUDIO_AI_Attach successfully.\n", u16DevId);

exit:
    CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_StartDma(MI_U16 u16DevId)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MHAL_AI_Dma_e           enAiDma;
    MI_S32                  s32Ret;

    AI_CHECK_DEV(2141, u16DevId);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsMutexLock(&pDevImplStatus->stResourceLock);
    enAiDma = _MI_AI_IMPL_MiDevToMhalDev(u16DevId);
    DBG_INFO(2150, "MHAL_AUDIO_AI_Start enAiDma[%d].\n", enAiDma);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_Start(enAiDma);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2154, "MI AI device %d failed to call MHAL_AUDIO_AI_Start.\n", u16DevId);
        goto exit;
    }
    DBG_INFO(2159, "MI AI device %d call MHAL_AUDIO_AI_Start successfully.\n", u16DevId);

exit:
    CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_CloseDma(MI_U16 u16DevId)
{
    MHAL_AI_Dma_e enAiDma;

    AI_CHECK_DEV(2179, u16DevId);
    enAiDma = _MI_AI_IMPL_MiDevToMhalDev(u16DevId);
    if (g_pImplStatus[u16DevId].eDevStatus == E_MI_AI_STATUS_STARTED)
    {
        DBG_INFO(2185, "MHAL_AUDIO_AI_Stop enAiDma[%d].\n", enAiDma);
        if (MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_Stop(enAiDma) != MI_SUCCESS)
        {
            DBG_ERR(2189, "MI AI device %d failed to call MHAL_AUDIO_AI_Stop.\n", u16DevId);
        }
    }
    if (AI_IS_ATTACHED(g_pImplStatus[u16DevId].eDevStatus))
    {
        DBG_INFO(2195, "MHAL_AUDIO_AI_Close enAiDma[%d].\n", enAiDma);
        if (MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_Close(enAiDma) != MI_SUCCESS)
        {
            DBG_ERR(2199, "MI AI device %d failed to call MHAL_AUDIO_AI_Close.\n", u16DevId);
        }
    }
    return MI_SUCCESS;
}

static void _MI_AI_IMPL_DoXrunCb(void *pUsrData)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus = (_MI_AI_DevImplStatus_t *)pUsrData;

    g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pDevImplStatus->hDevSysHandle, 0, -1, FALSE);
    CamOsAtomicIncReturn(&pDevImplStatus->u32XrunIsrCnt);
}

static void _MI_AI_IMPL_HwWdmaCb(void *pUsrData)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus = (_MI_AI_DevImplStatus_t *)pUsrData;
    CamOsTimespec_t         stTime;

    CamOsGetMonotonicTime(&stTime);
    pDevImplStatus->stLastMonotonicTime = pDevImplStatus->stCurMonotonicTime;
    pDevImplStatus->stCurMonotonicTime  = stTime;
    CamOsAtomicIncReturn(&pDevImplStatus->u32TriggerIsrCnt);
    g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pDevImplStatus->hDevSysHandle, 0, -1, FALSE);
}

static MI_S32 _MI_AI_IMPL_MhalIsrConfig(MI_U16 u16DevId)
{
    _MI_AI_DevImplStatus_t        *pDevImplStatus = &g_pImplStatus[u16DevId];
    MHAL_AI_Dma_e                  enAiDma        = _MI_AI_IMPL_MiDevToMhalDev(u16DevId);
    MHAL_AUDIO_IntCallBackConfig_t stIntCallBackConfig;
    MI_S32                         s32Ret;

    CamOsMemset(&stIntCallBackConfig, 0, sizeof(stIntCallBackConfig));
    stIntCallBackConfig.enType = E_MHAL_AUDIO_INT_CALLBACK_PERIOD_SIZE;
    stIntCallBackConfig.pFunc  = _MI_AI_IMPL_HwWdmaCb;
    stIntCallBackConfig.pParam = pDevImplStatus;
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_SetIntCallBackConfig(enAiDma, &stIntCallBackConfig);
    stIntCallBackConfig.enType = E_MHAL_AUDIO_INT_CALLBACK_AI_XRUN;
    stIntCallBackConfig.pFunc  = _MI_AI_IMPL_DoXrunCb;
    s32Ret |= MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_SetIntCallBackConfig(enAiDma, &stIntCallBackConfig);
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_HwTimerCb(void *pUsrData)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus = (_MI_AI_DevImplStatus_t *)pUsrData;
    CamOsTimespec_t         stTime;

    CamOsGetMonotonicTime(&stTime);
    pDevImplStatus->stLastMonotonicTime = pDevImplStatus->stCurMonotonicTime;
    pDevImplStatus->stCurMonotonicTime  = stTime;
    CamOsAtomicIncReturn(&pDevImplStatus->u32TriggerIsrCnt);
    g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pDevImplStatus->hDevSysHandle, 0, -1, FALSE);
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_InitTimer(MI_U16 u16DevId)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus = &g_pImplStatus[u16DevId];
    MI_U32                  u32IntervalMs  = TriggerIntervalMs[u16DevId];
    MI_U64                  u64PeriodMs;
    MI_S32                  s32Ret;

    u64PeriodMs = (MI_U64)pDevImplStatus->stDevAttr.u32PeriodSize * 1000 / pDevImplStatus->stDevAttr.enSampleRate;
    if (u32IntervalMs == 0 || u64PeriodMs < u32IntervalMs)
    {
        u32IntervalMs = u64PeriodMs / pDevImplStatus->u8ChnGrpCnt >> 1;
    }
    if (u32IntervalMs == 0)
    {
        u32IntervalMs = 1;
    }
    pDevImplStatus->u64TriggerUs = u32IntervalMs * 1000;
    s32Ret = g_mi_sys_internal_apis.mi_sys_RegisterHwTimer(pDevImplStatus->hDevSysHandle, _MI_AI_IMPL_HwTimerCb, pDevImplStatus, u32IntervalMs, &pDevImplStatus->pHwTimerHandle);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = g_mi_sys_internal_apis.mi_sys_EnableTimer(pDevImplStatus->hDevSysHandle, pDevImplStatus->pHwTimerHandle);
        if (s32Ret != MI_SUCCESS)
        {
            g_mi_sys_internal_apis.mi_sys_UnRegisterHwTimer(pDevImplStatus->hDevSysHandle, pDevImplStatus->pHwTimerHandle);
            pDevImplStatus->pHwTimerHandle = NULL;
        }
    }
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_DeinitTimer(MI_U16 u16DevId)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus = &g_pImplStatus[u16DevId];

    if (pDevImplStatus->pHwTimerHandle != NULL)
    {
        g_mi_sys_internal_apis.mi_sys_DisableTimer(pDevImplStatus->hDevSysHandle, pDevImplStatus->pHwTimerHandle);
        g_mi_sys_internal_apis.mi_sys_UnRegisterHwTimer(pDevImplStatus->hDevSysHandle, pDevImplStatus->pHwTimerHandle);
        pDevImplStatus->pHwTimerHandle = NULL;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_AllocTmpBuffer(MI_U16 u16DevId)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MI_U32                  u32Bytes;

    AI_CHECK_DEV(2391, u16DevId);
    pDevImplStatus                 = &g_pImplStatus[u16DevId];
    u32Bytes                       = _MI_AI_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat);
    pDevImplStatus->u32TmpBufSize  = pDevImplStatus->stDevAttr.u32PeriodSize * pDevImplStatus->u8MhalChnCnt * u32Bytes;
    pDevImplStatus->ps16TmpBufAddr = CamOsMemAlloc(pDevImplStatus->u32TmpBufSize);
    if (pDevImplStatus->ps16TmpBufAddr == NULL)
    {
        DBG_ERR(2401, "MI AI device %d failed to alloc tmp buffer.\n", u16DevId);
        return MI_AI_ERR_NOMEM;
    }
    DBG_INFO(2406, "MI AI device %d alloc tmp buffer successfully, tmp buffer addr[%px].\n", u16DevId, pDevImplStatus->ps16TmpBufAddr);
    CamOsMemset(pDevImplStatus->ps16TmpBufAddr, 0, pDevImplStatus->u32TmpBufSize);
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_FreeTmpBuffer(MI_U16 u16DevId)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;

    AI_CHECK_DEV(2427, u16DevId);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    if (pDevImplStatus->ps16TmpBufAddr != NULL)
    {
        CamOsMemRelease(pDevImplStatus->ps16TmpBufAddr);
        pDevImplStatus->ps16TmpBufAddr = NULL;
        pDevImplStatus->u32TmpBufSize  = 0;
    }
    return MI_SUCCESS;
}

MI_BOOL _MI_AI_IMPL_CheckIfsAttachToDevice(MI_U16 u16DevId, MI_AI_If_e *aenAiIfs, MI_U8 u8AiIfSize)
{
    MI_AI_If_e *penSupportIfs;
    MI_U8       u8SupportIfCnt;
    MI_U8       i;
    MI_U8       j;

    if (_MI_AI_IMPL_IsNormalDevice(u16DevId))
    {
        penSupportIfs  = g_enDev0SupportIfs;
        u8SupportIfCnt = sizeof(g_enDev0SupportIfs) / sizeof(g_enDev0SupportIfs[0]);
    }
    else if (u16DevId == MI_AUDIO_PASSTHROUGH_DEV_1)
    {
        penSupportIfs  = g_enPassthroughDev1SupportIfs;
        u8SupportIfCnt = sizeof(g_enPassthroughDev1SupportIfs) / sizeof(g_enPassthroughDev1SupportIfs[0]);
    }
    else
    {
        DBG_ERR(2468, "Dev%d is not support now !\n", u16DevId);
        return FALSE;
    }
    for (i = 0; i < u8AiIfSize; i++)
    {
        for (j = 0; j < u8SupportIfCnt; j++)
        {
            if (aenAiIfs[i] == penSupportIfs[j])
            {
                break;
            }
        }
        if (j == u8SupportIfCnt)
        {
            return FALSE;
        }
    }
    return TRUE;
}

static inline MI_S32 _MI_AI_IMPL_GetI2sRxUsingStateFromAttachIf(MI_AI_If_e *aenAiIfs, MI_U8 u8AiIfSize, MI_BOOL *bUseI2sRx, MI_U8 u8I2sSetNum)
{
    MI_U8 i;

    AI_CHECK_PTR(2507, aenAiIfs);
    for (i = 0; i < u8AiIfSize; i++)
    {
        switch (aenAiIfs[i])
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

    AI_CHECK_DEV(2576, u16DevId);
    AI_CHECK_PTR(2577, aenAiIfs);
    AI_CHECK_PTR(2578, pu8ChnGrpCnt);
    AI_CHECK_PTR(2579, penEchoAmount);
    if (!_MI_AI_IMPL_IsNormalDevice(u16DevId))
    {
        return MI_SUCCESS;
    }
    u8EchoIfCnt = _MI_AI_IMPL_GetAttachedEchoIfCnt(aenAiIfs, u8AttachIfCnt);
    if (u8EchoIfCnt < u8AttachIfCnt && u8EchoIfCnt != 0)
    {
        if (aenAiIfs[u8AttachIfCnt - 1] != E_MI_AI_IF_ECHO_A)
        {
            DBG_ERR(2590, "Echo must be the last interface when using echo.");
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
    }
    u8ChnCnt = MI_AI_IMPL_SoundModeToChannelCount(g_pImplStatus[u16DevId].stDevAttr.enSoundMode);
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

static inline MI_S32 _MI_AI_IMPL_CheckI2sAttrBeforeAttach(_MI_AI_DevImplStatus_t *pDevImplStatus, MI_BOOL *bUseI2sRx, MI_U8 u8I2sSetNum)
{
    MI_AUDIO_I2sConfig_t stZeroConfig = {0};
    MI_U16               u16DevId;
    MI_U8                i;

    AI_CHECK_PTR(2649, pDevImplStatus);
    u16DevId = _MI_AI_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    for (i = 0; i < u8I2sSetNum; i++)
    {
        if (bUseI2sRx[i])
        {
            if (CamOsMemcmp(&g_aI2sRxConfig[i].stExteCfg, &stZeroConfig, sizeof(stZeroConfig)) == 0)
            {
                DBG_ERR(2660, "The I2s Rx %c is uninitialized.\n", 'A' + i);
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
            if (pDevImplStatus->stDevAttr.enSampleRate != g_aI2sRxConfig[i].stExteCfg.enSampleRate)
            {
                DBG_ERR(2666, "The sample rate of I2S RX %c[%d] is not match to MI AI device %d[%d].\n", 'A' + i, g_aI2sRxConfig[i].stExteCfg.enSampleRate, u16DevId,
                        pDevImplStatus->stDevAttr.enSampleRate);
                return MI_AI_ERR_NOT_PERM;
            }
        }
    }
    return MI_SUCCESS;
}

static inline void _MI_AI_IMPL_AddI2sRxRefCnt(MI_BOOL *bUseI2sRx, MI_U8 u8I2sSetNum)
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

static inline void _MI_AI_IMPL_SubI2sRxRefCnt(MI_BOOL *bUseI2sRx, MI_U8 u8I2sSetNum)
{
    MI_AI_If_e enAiIf;
    MI_U8      i;

    for (i = 0; i < u8I2sSetNum; i++)
    {
        if (bUseI2sRx[i])
        {
            g_au8I2sRxRefCnt[i]--;
            if (g_au8I2sRxRefCnt[i] == 0)
            {
                CamOsMemset(&g_aI2sRxConfig[i].stExteCfg, 0, sizeof(g_aI2sRxConfig[i].stExteCfg));
                switch (i)
                {
                    case 1:
                        enAiIf = E_MI_AI_IF_I2S_B_01;
                        break;
                    case 2:
                        enAiIf = E_MI_AI_IF_I2S_C_01;
                        break;
                    case 3:
                        enAiIf = E_MI_AI_IF_I2S_D_01;
                        break;
                    default:
                        enAiIf = E_MI_AI_IF_I2S_A_01;
                        break;
                }
                _MI_AI_IMPL_UpdateIfStatus(enAiIf, E_MI_AI_IF_STATUS_UNINIT, FALSE);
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

    AI_CHECK_PTR(2777, pRootObj);
    pDevObj = mi_common_CjsonGetObjectItem(pRootObj, "DEV");
    if (pDevObj == NULL)
    {
        DBG_ERR(2784, "Failed to find \"DEV\" node in config file.\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (mi_common_CjsonGetObjectItem(pDevObj, "enFormat"))
    {
        pDevAttr->enFormat = mi_common_CjsonGetObjectItem(pDevObj, "enFormat")->valueint;
        AI_CHECK_FORMAT(2791, pDevAttr->enFormat);
    }
    else
    {
        DBG_ERR(2795, "Failed to find \"DEV:enFormat\" in config file.\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (mi_common_CjsonGetObjectItem(pDevObj, "enSoundMode"))
    {
        pDevAttr->enSoundMode = mi_common_CjsonGetObjectItem(pDevObj, "enSoundMode")->valueint;
        AI_CHECK_SOUND_MODE(2802, pDevAttr->enSoundMode);
    }
    else
    {
        DBG_ERR(2806, "Failed to find \"DEV:enSoundMode\" in config file.\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (mi_common_CjsonGetObjectItem(pDevObj, "enSampleRate"))
    {
        pDevAttr->enSampleRate = mi_common_CjsonGetObjectItem(pDevObj, "enSampleRate")->valueint;
        AI_CHECK_SAMPLE_RATE(2813, pDevAttr->enSampleRate);
    }
    else
    {
        DBG_ERR(2817, "Failed to find \"DEV:enSampleRate\" in config file.\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (mi_common_CjsonGetObjectItem(pDevObj, "u32PeriodSize"))
    {
        pDevAttr->u32PeriodSize = mi_common_CjsonGetObjectItem(pDevObj, "u32PeriodSize")->valueint;
        if (pDevAttr->u32PeriodSize == 0)
        {
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
    }
    else
    {
        DBG_ERR(2833, "Failed to find \"DEV:u32PeriodSize\" in config file.\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (mi_common_CjsonGetObjectItem(pDevObj, "bInterleaved"))
    {
        pDevAttr->bInterleaved = mi_common_CjsonGetObjectItem(pDevObj, "bInterleaved")->valueint ? TRUE : FALSE;
    }
    else
    {
        DBG_ERR(2845, "Failed to find \"DEV:bInterleaved\" in config file.\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_ParseIfFromCfgFile(cJSON *pRootObj, MI_AI_If_e *aenAiIfs, MI_U8 *pu8AiIfCnt)
{
    cJSON *pDevObj;
    MI_U8  u8Cnt;
    MI_U8  i;

    AI_CHECK_PTR(2866, pRootObj);
    pDevObj = mi_common_CjsonGetObjectItem(pRootObj, "DEV");
    if (pDevObj == NULL)
    {
        DBG_ERR(2873, "Failed to find \"DEV\" node in config file.\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (mi_common_CjsonGetObjectItem(pDevObj, "aenAiIfs") == NULL)
    {
        DBG_ERR(2892, "Failed to find \"DEV:aenAiIfs\" in config file.\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    u8Cnt       = mi_common_CjsonGetArraySize(mi_common_CjsonGetObjectItem(pDevObj, "aenAiIfs"));
    *pu8AiIfCnt = u8Cnt > AI_MAX_IF_SLOT ? AI_MAX_IF_SLOT : u8Cnt;
    for (i = 0; i < *pu8AiIfCnt; i++)
    {
        aenAiIfs[i] = mi_common_CjsonGetArrayItem(mi_common_CjsonGetObjectItem(pDevObj, "aenAiIfs"), i)->valueint;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_ParseUserMiscInfoFromCfgFile(cJSON *pRootObj, _MI_AI_UserCfgMiscInfo_t *pUserMiscInfo)
{
    cJSON *pMiscObj;

    AI_CHECK_PTR(2909, pRootObj);
    pMiscObj = mi_common_CjsonGetObjectItem(pRootObj, "MISC");
    if (pMiscObj == NULL)
    {
        DBG_INFO(2915, "Not find \"MISC\" node in config file.\n");
        return MI_SUCCESS;
    }
    if (mi_common_CjsonGetObjectItem(pMiscObj, "u32UserDmaBufSize") != NULL)
    {
        pUserMiscInfo->u32UserDmaBufSize = mi_common_CjsonGetObjectItem(pMiscObj, "u32UserDmaBufSize")->valueint;
    }
    else
    {
        DBG_INFO(2925, "Not find \"MISC:u32UserDmaBufSize\" in config file.\n");
        pUserMiscInfo->u32UserDmaBufSize = 0;
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AI_IMPL_ParseI2sRxAttrFromCfgFile(cJSON *pRootObj, MI_U8 u8I2sRxSetId, MI_AUDIO_I2sConfig_t *pstI2sConfig)
{
    cJSON *pI2sObj;
    char   szNode[16] = {0};

    AI_CHECK_PTR(2947, pRootObj);
    CamOsSnprintf(szNode, sizeof(szNode) - 1, "I2S_%c", 'A' + u8I2sRxSetId);
    pI2sObj = mi_common_CjsonGetObjectItem(pRootObj, szNode);
    if (pI2sObj == NULL)
    {
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (mi_common_CjsonGetObjectItem(pI2sObj, "enMode") == NULL)
    {
        DBG_INFO(2966, "Failed to find \"%s:enMode\" in config file.\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    pstI2sConfig->enMode = mi_common_CjsonGetObjectItem(pI2sObj, "enMode")->valueint;
    if (mi_common_CjsonGetObjectItem(pI2sObj, "enBitWidth") == NULL)
    {
        DBG_INFO(2976, "Failed to find \"%s:enBitWidth\" in config file.\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    pstI2sConfig->enBitWidth = mi_common_CjsonGetObjectItem(pI2sObj, "enBitWidth")->valueint;
    if (mi_common_CjsonGetObjectItem(pI2sObj, "enFormat") == NULL)
    {
        DBG_INFO(2986, "Failed to find \"%s:enFormat\" in config file.\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    pstI2sConfig->enFormat = mi_common_CjsonGetObjectItem(pI2sObj, "enFormat")->valueint;
    if (mi_common_CjsonGetObjectItem(pI2sObj, "enSampleRate") == NULL)
    {
        DBG_INFO(2996, "Failed to find \"%s:enSampleRate\" in config file.\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    pstI2sConfig->enSampleRate = mi_common_CjsonGetObjectItem(pI2sObj, "enSampleRate")->valueint;
    if (mi_common_CjsonGetObjectItem(pI2sObj, "enMclk") == NULL)
    {
        DBG_INFO(3006, "Failed to find \"%s:enMclk\" in config file[%s].\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    pstI2sConfig->enMclk = mi_common_CjsonGetObjectItem(pI2sObj, "enMclk")->valueint;
    if (mi_common_CjsonGetObjectItem(pI2sObj, "bSyncClock") == NULL)
    {
        DBG_INFO(3016, "Failed to find \"%s:bSyncClock\" in config file[%s].\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    pstI2sConfig->bSyncClock = mi_common_CjsonGetObjectItem(pI2sObj, "bSyncClock")->valueint ? TRUE : FALSE;
    if (mi_common_CjsonGetObjectItem(pI2sObj, "u32TdmSlots") == NULL)
    {
        DBG_INFO(3026, "Failed to find \"%s:u32TdmSlots\" in config file[%s].\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    pstI2sConfig->u32TdmSlots = mi_common_CjsonGetObjectItem(pI2sObj, "u32TdmSlots")->valueint;
    AI_CHECK_SAMPLE_RATE(3030, pstI2sConfig->enSampleRate);
    AI_CHECK_I2S_MODE(3031, pstI2sConfig->enMode);
    AI_CHECK_I2S_SLOTS(3046, pstI2sConfig);
    AI_CHECK_I2S_BITWIDTH(3057, pstI2sConfig->enBitWidth);
    return MI_SUCCESS;
}

static inline MI_AI_If_e _MI_AI_IMPL_GetI2sRxIfFromI2sRxSet(MI_U8 u8I2sRxIdx)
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

static inline MI_BOOL _MI_AI_IMPL_IsIfInI2sRxSet(MI_AI_If_e enAiIf, MI_U8 u8I2sRxSetNum)
{
    MI_AI_If_e enFirstIf = _MI_AI_IMPL_GetI2sRxIfFromI2sRxSet(u8I2sRxSetNum);

    return enAiIf >= enFirstIf && enAiIf < enFirstIf + 8;
}

void MI_AI_IMPL_InitGlobalData(void)
{
    MI_U8 i;
    MI_U8 j;

    g_stModInfo.bModInit = FALSE;
    if (g_pImplStatus == NULL)
    {
        g_pImplStatus = CamOsMemAlloc(sizeof(*g_pImplStatus) * AI_DEV_STATUS_NUM);
        MI_BUG_ON(3166, g_pImplStatus == NULL);
        CamOsMemset(g_pImplStatus, 0, sizeof(*g_pImplStatus) * AI_DEV_STATUS_NUM);
        for (i = 0; i < AI_DEV_STATUS_NUM; i++)
        {
            g_pImplStatus[i].eDevStatus = E_MI_AI_STATUS_UNINIT;
            CamOsMutexInit(&g_pImplStatus[i].stResourceLock);
            CamOsRwsemInit(&g_pImplStatus[i].stDevApiLock);
            CamOsRwsemInit(&g_pImplStatus[i].stMhalChnFileLock);
            CamOsRwsemInit(&g_pImplStatus[i].stMiChnGrpFileLock);
            for (j = 0; j < sizeof(g_pImplStatus[i].stChnGrpApiLock) / sizeof(g_pImplStatus[i].stChnGrpApiLock[0]); j++)
            {
                CamOsRwsemInit(&g_pImplStatus[i].stChnGrpApiLock[j]);
            }
        }
        for (i = 0; i < E_MI_AI_IF_MAX; i++)
        {
            g_aIfInfo[i].u32AttachMap = 0;
            g_aIfInfo[i].eIfStatus    = E_MI_AI_IF_STATUS_UNINIT;
            switch (i)
            {
                case E_MI_AI_IF_ADC_AB:
                case E_MI_AI_IF_ADC_CD:
                    g_aIfInfo[i].eIfMode     = E_MI_AI_IF_ADC_MODE;
                    g_aIfInfo[i].bTandemDpga = TRUE;
                    break;
                case E_MI_AI_IF_DMIC_A_01:
                case E_MI_AI_IF_DMIC_A_23:
                case E_MI_AI_IF_DMIC_A_45:
                    g_aIfInfo[i].eIfMode     = E_MI_AI_IF_DMIC_MODE;
                    g_aIfInfo[i].bTandemDpga = TRUE;
                    break;
                case E_MI_AI_IF_I2S_A_01 ... E_MI_AI_IF_I2S_D_ef:
                    g_aIfInfo[i].eIfMode     = E_MI_AI_IF_I2S_MODE;
                    g_aIfInfo[i].bTandemDpga = FALSE;
                    break;
                default:
                    g_aIfInfo[i].eIfMode     = E_MI_AI_IF_NONE_MODE;
                    g_aIfInfo[i].bTandemDpga = FALSE;
                    break;
            }
        }
    }
    if (gp_stMiAiModRefDbgOpsParam == NULL)
    {
        gp_stMiAiModRefDbgOpsParam = CamOsMemAlloc(sizeof(*gp_stMiAiModRefDbgOpsParam));
        MI_BUG_ON(3212, gp_stMiAiModRefDbgOpsParam == NULL);
        CamOsMemset(gp_stMiAiModRefDbgOpsParam, 0, sizeof(*gp_stMiAiModRefDbgOpsParam));
        gp_stMiAiModRefDbgOpsParam->pDevImplStatus = g_pImplStatus;
        gp_stMiAiModRefDbgOpsParam->pIfImplInfo    = &g_aIfInfo;
        gp_stMiAiModRefDbgOpsParam->pI2sRxConfig   = &g_aI2sRxConfig;
    }
    if (gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps == NULL)
    {
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps = CamOsMemAlloc(sizeof(*gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps));
        MI_BUG_ON(3221, gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps == NULL);
        CamOsMemset(gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps, 0, sizeof(*gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps));
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->IfToStr                 = MI_AI_IMPL_IfToStr;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->SoundModeToChannelCount = MI_AI_IMPL_SoundModeToChannelCount;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->I2sIfToI2sSet           = MI_AI_IMPL_I2sIfToI2sSet;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->MhalGetCurrDataLen      = MI_AI_IMPL_MhalGetCurrDataLen;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->MhalSetIfGain           = MI_AI_IMPL_MhalSetIfGain;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->MhalSetIfMute           = MI_AI_IMPL_MhalSetIfMute;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->MhalDpgaGain            = MI_AI_IMPL_MhalDpgaGain;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->MhalDpgaMute            = MI_AI_IMPL_MhalDpgaMute;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->MhalSineGenStart        = MI_AI_IMPL_MhalSineGenStart;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->MhalSineGenStop         = MI_AI_IMPL_MhalSineGenStop;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->MhalSetI2sRxChSwap      = MI_AI_IMPL_MhalSetI2sRxChSwap;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->MhalSetDmicShareI2sClk  = MI_AI_IMPL_MhalSetDmicShareI2sClk;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->OpenDumpMiChnFile       = MI_AI_IMPL_OpenDumpMiChnFile;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->CloseDumpMiChnFile      = MI_AI_IMPL_CloseDumpMiChnFile;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->OpenAllDumpMhalChnFile  = MI_AI_IMPL_OpenAllDumpMhalChnFile;
        gp_stMiAiModRefDbgOpsParam->pstAiProcfsOps->CloseAllDumpMhalChnFile = MI_AI_IMPL_CloseAllDumpMhalChnFile;
    }
}

void MI_AI_IMPL_DeInitGlobalData(void)
{
    MI_U8 i;
    MI_U8 j;

    if (g_pImplStatus != NULL)
    {
        for (i = 0; i < AI_DEV_STATUS_NUM; i++)
        {
            CamOsMutexDestroy(&g_pImplStatus[i].stResourceLock);
            CamOsRwsemDeinit(&g_pImplStatus[i].stDevApiLock);
            CamOsRwsemDeinit(&g_pImplStatus[i].stMhalChnFileLock);
            CamOsRwsemDeinit(&g_pImplStatus[i].stMiChnGrpFileLock);
            for (j = 0; j < sizeof(g_pImplStatus[i].stChnGrpApiLock) / sizeof(g_pImplStatus[i].stChnGrpApiLock[0]); j++)
            {
                CamOsRwsemDeinit(&g_pImplStatus[i].stChnGrpApiLock[j]);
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
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret;
    MI_U8                   i;

    DBG_ENTER(3314, "Enter %s", MI_SYS_Proc_FuncName());
    AI_CHECK_DEV(3317, u16DevId);
    AI_CHECK_PTR(3318, pstAttr);
    AI_CHECK_FORMAT(3319, pstAttr->enFormat);
    AI_CHECK_SOUND_MODE(3320, pstAttr->enSoundMode);
    AI_CHECK_SAMPLE_RATE(3321, pstAttr->enSampleRate);
    if (pstAttr->u32PeriodSize == 0)
    {
        DBG_ERR(3325, "The period size of MI AI device %d is invalid.\n", u16DevId);
        DBG_EXIT_ERR(3326, "Exit %s", MI_SYS_Proc_FuncName());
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
        }
        else
        {
            DBG_ERR(3344, "The status of MI AI device %d is not uninit.\n", u16DevId);
            s32Ret = MI_AI_ERR_NOT_PERM;
        }
        goto exit;
    }
    pDevImplStatus->stDevAttr = *pstAttr;
    s32Ret                    = _MI_AI_IMPL_RegisterDevice(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3357, "MI AI device %d failed to register dev.\n", u16DevId);
        goto exit;
    }
    DBG_INFO(3362, "MI AI device %d register dev successfully.\n", u16DevId);
    pDevImplStatus->bUsedDmaInterrupt        = bUsedDmaInterrupt;
    pDevImplStatus->eDevStatus               = E_MI_AI_STATUS_OPENED;
    pDevImplStatus->u64ReadDataFromMhalCount = 0;
    pDevImplStatus->u8CurProcessChnGrpIdx    = 0;
    pDevImplStatus->bDumpMhalChnEnable       = FALSE;
    pDevImplStatus->astMhalChnFile[0]        = NULL;
    for (i = 0; i < AI_MAX_CHNGRP_NUM; i++)
    {
        pDevImplStatus->astChnGrpImplStatus[i].bDumpMiChnEnable = FALSE;
        pDevImplStatus->astChnGrpImplStatus[i].astMiChnFile[i]  = NULL;
    }
    DBG_INFO(3380, "MI AI device %d open successfully. \n", u16DevId);
    pDevImplStatus->u8RefCnt++;
    CamOsRwsemUpWrite(&pDevImplStatus->stDevApiLock);
    DBG_EXIT_OK(3385, "Exit %s", MI_SYS_Proc_FuncName());
    return MI_SUCCESS;

exit:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevApiLock);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_AttachIf(MI_U16 u16DevId, MI_AI_If_e *aenAiIfs, MI_U8 u8AiIfSize)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MI_BOOL                 abUseI2sRx[AI_I2S_SET_NUM] = {0};
    MI_BOOL                 bNormalDev;
    MI_S32                  s32Ret;

    DBG_ENTER(3410, "Enter %s", MI_SYS_Proc_FuncName());
    AI_CHECK_DEV(3412, u16DevId);
    AI_CHECK_PTR(3413, aenAiIfs);
    if (u8AiIfSize == 0 || u8AiIfSize > AI_MAX_IF_SLOT)
    {
        DBG_ERR(3417, "invalid u8AiIfSize[%d].\n", u8AiIfSize);
        DBG_EXIT_ERR(3418, "Exit %s", MI_SYS_Proc_FuncName());
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevApiLock);
    if (pDevImplStatus->eDevStatus == E_MI_AI_STATUS_UNINIT)
    {
        DBG_ERR(3429, "The status of MI AI device %d is not opened.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto exit;
    }
    if (pDevImplStatus->eDevStatus != E_MI_AI_STATUS_OPENED)
    {
        if (CamOsMemcmp(aenAiIfs, pDevImplStatus->aenAiIfs, u8AiIfSize * sizeof(*aenAiIfs)) == 0)
        {
            s32Ret = MI_SUCCESS;
        }
        else
        {
            DBG_ERR(3442, "The status of MI AI device %d is not opened or already attached.\n", u16DevId);
            s32Ret = MI_AI_ERR_NOT_PERM;
        }
        goto exit;
    }
    _MI_AI_IMPL_GetI2sRxUsingStateFromAttachIf(aenAiIfs, u8AiIfSize, abUseI2sRx, AI_I2S_SET_NUM);
    s32Ret = _MI_AI_IMPL_CheckI2sAttrBeforeAttach(pDevImplStatus, abUseI2sRx, AI_I2S_SET_NUM);
    if (s32Ret != MI_SUCCESS)
    {
        goto exit;
    }
    if (!_MI_AI_IMPL_CheckIfsAttachToDevice(u16DevId, aenAiIfs, u8AiIfSize))
    {
        DBG_ERR(3459, "Dev%d can not support this interface array.\n", u16DevId);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto exit;
    }
    CamOsMemcpy(pDevImplStatus->aenAiIfs, aenAiIfs, u8AiIfSize * sizeof(*aenAiIfs));
    pDevImplStatus->u8MhalChnCnt = u8AiIfSize * AI_CHN_PER_IF;
    if (pDevImplStatus->u8MhalChnCnt == 6)
    {
        pDevImplStatus->aenAiIfs[3]  = E_MI_AI_IF_ECHO_A;
        pDevImplStatus->u8MhalChnCnt = 8;
    }
    s32Ret = _MI_AI_IMPL_GetChnGrpCntAndEchoAmount(u16DevId, aenAiIfs, u8AiIfSize, &pDevImplStatus->u8ChnGrpCnt, &pDevImplStatus->enEchoAmount);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3495, "MI AI device %d get channel group count error!\n", u16DevId);
        goto exit;
    }
    bNormalDev = _MI_AI_IMPL_IsNormalDevice(u16DevId);
    if (bNormalDev)
    {
        CamOsMutexLock(&pDevImplStatus->stResourceLock);
        if (!pDevImplStatus->bResume)
        {
            s32Ret = _MI_AI_IMPL_AllocDmaBuffer(u16DevId);
        }
        else
        {
            DBG_INFO(3506, "AI Resume Don't need alloc buffer\n");
        }
        CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3516, "MI AI device %d failed to alloc dma buffer.\n", u16DevId);
            goto exit;
        }
        DBG_INFO(3519, "MI AI device %d alloc dma buffer successfully.\n", u16DevId);
        CamOsMutexLock(&pDevImplStatus->stResourceLock);
        if (!pDevImplStatus->bResume)
        {
            s32Ret = _MI_AI_IMPL_AllocTmpBuffer(u16DevId);
        }
        else
        {
            DBG_INFO(3525, "AI Resume Don't need alloc buffer");
        }
        CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3535, "MI AI device %d failed to alloc tmp buffer.\n", u16DevId);
            goto free_dma_buffer;
        }
        DBG_INFO(3538, "MI AI device %d alloc tmp buffer successfully.\n", u16DevId);
    }
    s32Ret = _MI_AI_IMPL_OpenDma(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3545, "MI AI device %d failed to open dma. \n", u16DevId);
        goto free_tmp_buffer;
    }
    s32Ret = _MI_AI_IMPL_AttachDma(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3553, "MI AI device %d failed to attach dma. \n", u16DevId);
        goto close_dma;
    }
    _MI_AI_IMPL_AddI2sRxRefCnt(abUseI2sRx, AI_I2S_SET_NUM);
    if (bNormalDev)
    {
        if (pDevImplStatus->bUsedDmaInterrupt)
        {
            DBG_INFO(3563, "Used audio IP HW interrupt!\n");
            s32Ret = _MI_AI_IMPL_MhalIsrConfig(u16DevId);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(3567, "MI AI device %d failed to config wdma isr. \n", u16DevId);
                goto sub_ref;
            }
        }
        else
        {
            DBG_INFO(3574, "Used HW timer interrupt!\n");
            s32Ret = _MI_AI_IMPL_InitTimer(u16DevId);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(3578, "MI AI device %d failed to init timer. \n", u16DevId);
                goto sub_ref;
            }
        }
    }
    pDevImplStatus->eDevStatus = E_MI_AI_STATUS_ATTACHED;
    _MI_AI_IMPL_UpdateIfAttachStatus(u16DevId, aenAiIfs, u8AiIfSize, TRUE);
    CamOsRwsemUpWrite(&pDevImplStatus->stDevApiLock);
    DBG_EXIT_OK(3589, "Exit %s", MI_SYS_Proc_FuncName());
    return MI_SUCCESS;

sub_ref:
    _MI_AI_IMPL_SubI2sRxRefCnt(abUseI2sRx, AI_I2S_SET_NUM);
close_dma:
    _MI_AI_IMPL_CloseDma(u16DevId);
free_tmp_buffer:
    _MI_AI_IMPL_FreeTmpBuffer(u16DevId);
free_dma_buffer:
    _MI_AI_IMPL_FreeDmaBuffer(u16DevId);
exit:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevApiLock);
    DBG_EXIT_ERR(3612, "Exit %s", MI_SYS_Proc_FuncName());
    return s32Ret;
}

MI_S32 MI_AI_IMPL_Close(MI_U16 u16DevId)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MI_BOOL                 abUseI2sRx[AI_I2S_SET_NUM] = {0};
    MI_BOOL                 bNormalDev;
    MI_S32                  s32Ret = MI_SUCCESS;
    MI_U8                   i;

    AI_CHECK_DEV(3630, u16DevId);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevApiLock);
    if (pDevImplStatus->eDevStatus == E_MI_AI_STATUS_UNINIT)
    {
        goto exit;
    }
    pDevImplStatus->u8RefCnt--;
    if (pDevImplStatus->u8RefCnt != 0)
    {
        goto exit;
    }
    bNormalDev = _MI_AI_IMPL_IsNormalDevice(u16DevId);
    if (bNormalDev)
    {
        for (i = 0; i < AI_MAX_CHNGRP_NUM; i++)
        {
            if (pDevImplStatus->astChnGrpImplStatus[i].u8RefCnt)
            {
                DBG_ERR(3655, "MI AI device %d Chn%d is enabled.\n", u16DevId, i);
                pDevImplStatus->u8RefCnt++;
                s32Ret = MI_AI_ERR_BUSY;
                goto exit;
            }
        }
        if (!pDevImplStatus->bUsedDmaInterrupt)
        {
            s32Ret = _MI_AI_IMPL_DeinitTimer(u16DevId);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(3667, "MI AI device %d failed to deinit timer.\n", u16DevId);
            }
            DBG_INFO(3669, "MI AI device %d deinit timer successfully.\n", u16DevId);
        }
    }
    CamOsMutexLock(&pDevImplStatus->stResourceLock);
    s32Ret = _MI_AI_IMPL_CloseDma(u16DevId);
    CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3679, "MI AI device %d failed to close dma.\n", u16DevId);
    }
    DBG_INFO(3681, "MI AI device %d close dma successfully.\n", u16DevId);
    if (bNormalDev)
    {
        CamOsMutexLock(&pDevImplStatus->stResourceLock);
        s32Ret = _MI_AI_IMPL_FreeTmpBuffer(u16DevId);
        CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3691, "MI AI device %d failed to free tmp buffer.\n", u16DevId);
        }
        DBG_INFO(3693, "MI AI device %d free tmp buffer successfully.\n", u16DevId);
        CamOsMutexLock(&pDevImplStatus->stResourceLock);
        s32Ret = _MI_AI_IMPL_FreeDmaBuffer(u16DevId);
        CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3701, "MI AI device %d failed to free dma buffer.\n", u16DevId);
        }
        DBG_INFO(3703, "MI AI device %d free dma buffer successfully.\n", u16DevId);
    }
    s32Ret = _MI_AI_IMPL_UnRegisterDevice(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3710, "MI AI device %d destroy device error!!!\n", u16DevId);
    }
    DBG_INFO(3712, "MI AI device %d destroy device successfully.\n", u16DevId);
    CamOsRwsemDownWrite(&pDevImplStatus->stMhalChnFileLock);
    if (pDevImplStatus->bDumpMhalChnEnable)
    {
        MI_AI_IMPL_CloseAllDumpMhalChnFile(pDevImplStatus);
        pDevImplStatus->bDumpMhalChnEnable = FALSE;
    }
    CamOsRwsemUpWrite(&pDevImplStatus->stMhalChnFileLock);
    if (AI_IS_ATTACHED(pDevImplStatus->eDevStatus))
    {
        _MI_AI_IMPL_GetI2sRxUsingStateFromAttachIf(pDevImplStatus->aenAiIfs, AI_MAX_IF_SLOT, abUseI2sRx, AI_I2S_SET_NUM);
        _MI_AI_IMPL_SubI2sRxRefCnt(abUseI2sRx, AI_I2S_SET_NUM);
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

exit:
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

    AI_CHECK_DEV(3781, u16DevId);
    AI_CHECK_PTR(3782, pu8ChnNumOfDev);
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

    AI_CHECK_DEV(3806, u16DevId);
    AI_CHECK_PTR(3807, pstAttr);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    if (pDevImplStatus->eDevStatus == E_MI_AI_STATUS_UNINIT)
    {
        DBG_ERR(3814, "The status of MI AI device %d is not opened.\n", u16DevId);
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

    AI_CHECK_DEV(3842, u16DevId);
    AI_CHECK_CHNGRP(3843, u16DevId, u8ChnGrpId);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    CamOsRwsemDownWrite(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpId]);
    if (!AI_IS_ATTACHED(pDevImplStatus->eDevStatus))
    {
        DBG_ERR(3856, "The status of MI AI device %d is not attached.\n", u16DevId);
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
            DBG_ERR(3874, "MI AI device %d failed to start dma.\n", u16DevId);
            s32Ret = MI_AI_ERR_BUSY;
            goto exit;
        }
        DBG_INFO(3879, "MI AI device %d start dma successfully.\n", u16DevId);
        pDevImplStatus->eDevStatus               = E_MI_AI_STATUS_STARTED;
        pDevImplStatus->u64ReadDataFromMhalCount = 0;
    }
    s32Ret = g_mi_sys_internal_apis.mi_sys_EnableChannel(pDevImplStatus->hDevSysHandle, u8ChnGrpId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3888, "MI AI device %d Chn%d failed to enable channel.\n", u16DevId, u8ChnGrpId);
        goto exit;
    }
    s32Ret = g_mi_sys_internal_apis.mi_sys_EnableOutputPort(pDevImplStatus->hDevSysHandle, u8ChnGrpId, 0, FALSE);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3896, "MI AI device %d Chn %d failed to enable output port.\n", u16DevId, u8ChnGrpId);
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
    MI_U8                      i;

    AI_CHECK_DEV(3929, u16DevId);
    AI_CHECK_CHNGRP(3930, u16DevId, u8ChnGrpId);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    CamOsRwsemDownWrite(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpId]);
    if (!AI_IS_ATTACHED(pDevImplStatus->eDevStatus))
    {
        DBG_ERR(3943, "The status of MI AI device %d is not attached/started.\n", u16DevId);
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
    s32Ret = g_mi_sys_internal_apis.mi_sys_DisableChannel(pDevImplStatus->hDevSysHandle, u8ChnGrpId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3960, "MI AI device %d Chn%d failed to disable channel.\n", u16DevId, u8ChnGrpId);
        goto exit;
    }
    s32Ret = g_mi_sys_internal_apis.mi_sys_DisableOutputPort(pDevImplStatus->hDevSysHandle, u8ChnGrpId, 0, FALSE, -1);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3966, "MI AI device %d Chn%d failed to disable output port.\n", u16DevId, u8ChnGrpId);
        goto exit;
    }
    CamOsRwsemDownWrite(&pDevImplStatus->stMiChnGrpFileLock);
    if (pChnGrpStatus->bDumpMiChnEnable)
    {
        for (i = 0; i < 8; i++)
        {
            if (pChnGrpStatus->astMiChnFile[i] != NULL)
            {
                CamFsClose(pChnGrpStatus->astMiChnFile[i]);
                pChnGrpStatus->astMiChnFile[i] = NULL;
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
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret;
    MI_S8                   s8ChnCnt;
    MI_S8                   s8Size;
    MI_U8                   u8StartChn;
    MI_U8                   i;

    AI_CHECK_DEV(4023, u16DevId);
    AI_CHECK_CHNGRP(4039, u16DevId, u8ChnGrpIdx);
    AI_CHECK_PTR(4040, abMutes);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    CamOsRwsemDownWrite(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpIdx]);
    if (!AI_IS_ATTACHED(pDevImplStatus->eDevStatus))
    {
        DBG_ERR(4035, "The status of MI AI device %d is not attached.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto exit;
    }
    s8ChnCnt = MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    s8Size   = (MI_U8)s8ChnCnt > u8MuteSize ? u8MuteSize : (MI_U8)s8ChnCnt;
    s8Size   = s8Size > AI_GRP_CHN_MAX ? AI_GRP_CHN_MAX : s8Size;
    CamOsMemcpy(pDevImplStatus->astChnGrpImplStatus[u8ChnGrpIdx].abMutes, abMutes, s8Size);
    u8StartChn = u8ChnGrpIdx * s8ChnCnt;
    for (i = u8StartChn; i < (MI_U8)(u8StartChn + s8Size); i++)
    {
        if (i / AI_CHN_PER_IF < AI_MAX_IF_SLOT && g_aIfInfo[pDevImplStatus->aenAiIfs[i / AI_CHN_PER_IF]].bTandemDpga)
        {
            DBG_INFO(4053, "MI_AI_IMPL_MhalDpgaMute dev[%d] u8ChId[%d] bEnable[%d].\n", u16DevId, i, pDevImplStatus->astChnGrpImplStatus[u8ChnGrpIdx].abMutes[i - u8StartChn]);
            s32Ret = MI_AI_IMPL_MhalDpgaMute(u16DevId, i, pDevImplStatus->astChnGrpImplStatus[u8ChnGrpIdx].abMutes[i - u8StartChn]);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(4059, "Dev%d Chn%d MI_AI_IMPL_MhalDpgaMute failed.\n", u16DevId, i);
                DBG_ERR(4060, "MI AI device %d ChnGrp %d Chn %d failed to set mute.\n", u16DevId, u8ChnGrpIdx, i - u8StartChn);
                s32Ret = MI_AI_ERR_BUSY;
                goto exit;
            }
            DBG_INFO(4065, "MI AI device %d ChnGrp %d Chn %d set mute successfully.\n", u16DevId, u8ChnGrpIdx, i % (MI_U8)s8ChnCnt);
        }
    }
    s32Ret = MI_SUCCESS;

exit:
    CamOsRwsemUpWrite(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpIdx]);
    CamOsRwsemUpRead(&pDevImplStatus->stDevApiLock);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_GetMute(MI_U16 u16DevId, MI_U8 u8ChnGrpIdx, MI_BOOL *abMutes, MI_U8 *pu8MuteSize)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret = MI_SUCCESS;
    MI_U8                   u8ChnCnt;

    AI_CHECK_DEV(4092, u16DevId);
    AI_CHECK_CHNGRP(4093, u16DevId, u8ChnGrpIdx);
    AI_CHECK_PTR(4094, abMutes);
    AI_CHECK_PTR(4095, pu8MuteSize);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    CamOsRwsemDownRead(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpIdx]);
    if (!AI_IS_ATTACHED(pDevImplStatus->eDevStatus))
    {
        DBG_ERR(4107, "The status of MI AI device %d is not attached.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto exit;
    }
    u8ChnCnt     = MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    *pu8MuteSize = u8ChnCnt;
    CamOsMemcpy(abMutes, pDevImplStatus->astChnGrpImplStatus[u8ChnGrpIdx].abMutes, u8ChnCnt > AI_GRP_CHN_MAX ? AI_GRP_CHN_MAX : u8ChnCnt);

exit:
    CamOsRwsemUpRead(&pDevImplStatus->stDevApiLock);
    CamOsRwsemUpRead(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpIdx]);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_SetDpgaGain(MI_U16 u16DevId, MI_U8 u8ChnGrpIdx, const MI_S16 *as16DpgaGain, MI_U8 u8GainSize)
{
    _MI_AI_DevImplStatus_t    *pDevImplStatus;
    _MI_AI_ChnGrpImplStatus_t *pChnGrpStatus = NULL;
    MI_S32                     s32Ret;
    MI_S8                      s8ChnCnt = 0;
    MI_S8                      s8Size;
    MI_U8                      u8EchoIfSlotIdx;
    MI_U8                      u8StartChn;
    MI_U8                      i;

    AI_CHECK_DEV(4144, u16DevId);
    AI_CHECK_CHNGRP_OR_ECHO(4145, u16DevId, u8ChnGrpIdx);
    AI_CHECK_PTR(4146, as16DpgaGain);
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
        DBG_ERR(4167, "The status of MI AI device %d is not attached.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto exit;
    }
    if (u8ChnGrpIdx == MI_AI_ECHO_CHN_GROUP_ID)
    {
        if (!_MI_AI_IMPL_CheckAttachedEchoAndGetIdx(pDevImplStatus, &u8EchoIfSlotIdx))
        {
            DBG_ERR(4176, "MI AI device %d does not attach echo.\n", u16DevId);
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            goto exit;
        }
        s8Size = u8GainSize > AI_ECHO_CHN_NUM ? AI_ECHO_CHN_NUM : u8GainSize;
    }
    else
    {
        pChnGrpStatus = &pDevImplStatus->astChnGrpImplStatus[u8ChnGrpIdx];
        s8ChnCnt      = MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
        s8Size        = u8GainSize > (MI_U8)s8ChnCnt ? (MI_U8)s8ChnCnt : u8GainSize;
        s8Size        = s8Size > AI_GRP_CHN_MAX ? AI_GRP_CHN_MAX : s8Size;
    }
    for (i = 0; i < (MI_U8)s8Size; i++)
    {
        if (as16DpgaGain[i] < AI_MIN_DPGA_GAIN || as16DpgaGain[i] > AI_MAX_DPGA_GAIN)
        {
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            goto exit;
        }
    }
    if (u8ChnGrpIdx == MI_AI_ECHO_CHN_GROUP_ID)
    {
        CamOsMemcpy(pDevImplStatus->as16EchoDpgaGain, as16DpgaGain, (MI_U8)s8Size * sizeof(*as16DpgaGain));
        u8StartChn = u8EchoIfSlotIdx * AI_CHN_PER_IF;
        for (i = u8StartChn; i < (MI_U8)(u8StartChn + s8Size); i++)
        {
            DBG_INFO(4206, "MI_AI_IMPL_MhalDpgaGain dev[%d] u8ChId[%d] s16Gain[%d].\n", u16DevId, i, pDevImplStatus->as16EchoDpgaGain[i - u8StartChn]);
            s32Ret = MI_AI_IMPL_MhalDpgaGain(u16DevId, i, pDevImplStatus->as16EchoDpgaGain[i - u8StartChn]);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_INFO(4212, "Dev%d Chn%d MI_AI_IMPL_MhalDpgaGain failed.\n", u16DevId, i);
                DBG_ERR(4213, "MI AI device %d failed to set echo dpga gain.\n", u16DevId);
                s32Ret = MI_AI_ERR_BUSY;
                goto exit;
            }
            DBG_INFO(4218, "MI AI device %d set echo dpga gain successfully.\n", u16DevId);
        }
    }
    else
    {
        u8StartChn = u8ChnGrpIdx * s8ChnCnt;
        CamOsMemcpy(pChnGrpStatus->as16DpgaGain, as16DpgaGain, (MI_U8)s8Size * sizeof(*as16DpgaGain));
        for (i = u8StartChn; i < (MI_U8)(u8StartChn + s8Size); i++)
        {
            if (i / AI_CHN_PER_IF < AI_MAX_IF_SLOT && g_aIfInfo[pDevImplStatus->aenAiIfs[i / AI_CHN_PER_IF]].bTandemDpga)
            {
                DBG_INFO(4231, "MI_AI_IMPL_MhalDpgaGain dev[%d] u8ChId[%d] s16Gain[%d].\n", u16DevId, i, pChnGrpStatus->as16DpgaGain[i - u8StartChn]);
                s32Ret = MI_AI_IMPL_MhalDpgaGain(u16DevId, i, pChnGrpStatus->as16DpgaGain[i - u8StartChn]);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(4237, "Dev%d Chn%d MI_AI_IMPL_MhalDpgaGain failed.\n", u16DevId, i);
                    DBG_ERR(4238, "MI AI device %d ChnGrp %d Chn %d failed to set dpga gain.\n", u16DevId, u8ChnGrpIdx, i - u8StartChn);
                    s32Ret = MI_AI_ERR_BUSY;
                    goto exit;
                }
                DBG_INFO(4243, "MI AI device %d ChnGrp %d Chn %d set dpga gain successfully.\n", u16DevId, u8ChnGrpIdx, i - u8StartChn);
            }
        }
    }
    s32Ret = MI_SUCCESS;

exit:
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

    AI_CHECK_DEV(4281, u16DevId);
    AI_CHECK_CHNGRP_OR_ECHO(4282, u16DevId, u8ChnGrpIdx);
    AI_CHECK_PTR(4283, as16DpgaGain);
    AI_CHECK_PTR(4284, pu8GainSize);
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
        DBG_ERR(4304, "The status of MI AI device %d is not attached.\n", u16DevId);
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
        u8ChnCnt     = MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
        *pu8GainSize = u8ChnCnt;
        CamOsMemcpy(as16DpgaGain, pDevImplStatus->astChnGrpImplStatus[u8ChnGrpIdx].as16DpgaGain,
                    (u8ChnCnt > AI_GRP_CHN_MAX ? AI_GRP_CHN_MAX : u8ChnCnt) * sizeof(*as16DpgaGain));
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
    AI_CHECK_IF(4348, enAiIf);
    switch (g_aIfInfo[enAiIf].eIfMode)
    {
        case E_MI_AI_IF_ADC_MODE:
            if (s16LeftGain < 0 || s16LeftGain > AI_MAX_AMIC_IF_GAIN || s16RightGain < 0 || s16RightGain > AI_MAX_AMIC_IF_GAIN)
            {
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
            break;
        case E_MI_AI_IF_DMIC_MODE:
            if (s16LeftGain < 0 || s16LeftGain > AI_MAX_DMIC_IF_GAIN || s16RightGain < 0 || s16RightGain > AI_MAX_DMIC_IF_GAIN)
            {
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
            break;
        default:
            return MI_SUCCESS;
    }
    DBG_INFO(4366, "MI_AI_IMPL_MhalSetIfGain enAiIf[%d] s16LeftIfGain[%d] s16RightIfGain[%d].\n", enAiIf, s16LeftGain, s16RightGain);
    if (MI_AI_IMPL_MhalSetIfGain(enAiIf, s16LeftGain, s16RightGain) != MI_SUCCESS)
    {
        DBG_ERR(4371, "If[%d] MI_AI_IMPL_MhalSetIfGain failed.\n", enAiIf);
        DBG_ERR(4372, "MI AI device failed to if[%d] gain.\n", enAiIf);
        return MI_AI_ERR_BUSY;
    }
    DBG_INFO(4376, "MI AI device set if[%d] gain successfully.\n", enAiIf);
    g_aIfInfo[enAiIf].stGain.s16LeftGain  = s16LeftGain;
    g_aIfInfo[enAiIf].stGain.s16RightGain = s16RightGain;
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_GetIfGain(MI_AI_If_e enAiIf, MI_S16 *ps16LeftGain, MI_S16 *ps16RightGain)
{
    AI_CHECK_IF(4393, enAiIf);
    AI_CHECK_PTR(4394, ps16LeftGain);
    AI_CHECK_PTR(4395, ps16RightGain);
    *ps16LeftGain  = g_aIfInfo[enAiIf].stGain.s16LeftGain;
    *ps16RightGain = g_aIfInfo[enAiIf].stGain.s16RightGain;
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_SetI2sConfig(MI_AI_If_e enAiIf, MI_AUDIO_I2sConfig_t *pstConfig)
{
    MHAL_AUDIO_I2sCfg_t stI2sCfg;
    MHAL_AI_IF_e        enMhalIf;
    MI_S32              s32I2sSet;
    char                szIf[32];

    AI_CHECK_IF(4417, enAiIf);
    AI_CHECK_I2S_IF(enAiIf);
    AI_CHECK_PTR(4419, pstConfig);
    AI_CHECK_SAMPLE_RATE(4421, pstConfig->enSampleRate);
    AI_CHECK_I2S_MODE(4422, pstConfig->enMode);
    AI_CHECK_I2S_SLOTS(4440, pstConfig);
    AI_CHECK_I2S_FORMAT(4455, pstConfig->enFormat);
    AI_CHECK_I2S_BITWIDTH(4456, pstConfig->enBitWidth);
    AI_CHECK_I2S_MCLK(4457, pstConfig->enMclk);
    s32I2sSet = MI_AI_IMPL_I2sIfToI2sSet(enAiIf);
    if (s32I2sSet == -1)
    {
        DBG_ERR(4462, "MI AI device can not identify this interface[%d].\n", enAiIf);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (g_au8I2sRxRefCnt[s32I2sSet])
    {
        if (CamOsMemcmp(pstConfig, &g_aI2sRxConfig[s32I2sSet].stExteCfg, sizeof(*pstConfig)) == 0)
        {
            return MI_SUCCESS;
        }
        DBG_ERR(4471, "MI_AI I2S RX %c in use.\n", 'A' + s32I2sSet);
        return MI_AI_ERR_BUSY;
    }
    CamOsMemset(&stI2sCfg, 0, sizeof(stI2sCfg));
    enMhalIf             = _MI_AI_IMPL_MiIfToMhalIf(enAiIf);
    stI2sCfg.enMode      = _MI_AI_IMPL_MiI2sModeToMhalI2sMode(pstConfig->enMode);
    stI2sCfg.enWidth     = _MI_AI_IMPL_MiI2sBitWidthToMhalI2sBitWidth(pstConfig->enBitWidth);
    stI2sCfg.enFmt       = _MI_AI_IMPL_MiI2sFormatToMhalI2sFormat(pstConfig->enFormat);
    stI2sCfg.enRate      = _MI_AI_IMPL_MiSampleRateToMhalSampleRate(pstConfig->enSampleRate);
    stI2sCfg.enMck       = _MI_AI_IMPL_MiI2sMclkToMhalI2sMclk(pstConfig->enMclk);
    stI2sCfg.en4WireMode = pstConfig->bSyncClock ? E_MHAL_AUDIO_4WIRE_ON : E_MHAL_AUDIO_4WIRE_OFF;
    if (pstConfig->enMode <= E_MI_AUDIO_I2S_MODE_I2S_SLAVE)
    {
        pstConfig->u32TdmSlots = 2;
    }
    stI2sCfg.u16Channels = pstConfig->u32TdmSlots;
    DBG_INFO(4496, "MHAL_AUDIO_AI_If_Setting enAiIf[%d] enMode[%d] enWidth[%d] enFmt[%d] enRate[%d]    enMck[%d] en4WireMode[%d] u16Channels[%d].\n", enMhalIf, stI2sCfg.enMode, stI2sCfg.enWidth,
             stI2sCfg.enFmt, stI2sCfg.enRate, stI2sCfg.enMck, stI2sCfg.en4WireMode, stI2sCfg.u16Channels);
    stI2sCfg.bDetailNeed = g_aI2sRxConfig[s32I2sSet].stInteCfg.bDetailNeed;
    stI2sCfg.bWsFmt      = g_aI2sRxConfig[s32I2sSet].stInteCfg.bWsFmt;
    stI2sCfg.bWsInv      = g_aI2sRxConfig[s32I2sSet].stInteCfg.bWsInv;
    stI2sCfg.nWsWidth    = g_aI2sRxConfig[s32I2sSet].stInteCfg.u8WsWidth;
    stI2sCfg.bBckInv     = g_aI2sRxConfig[s32I2sSet].stInteCfg.bBckInv;
    stI2sCfg.nShortFF    = g_aI2sRxConfig[s32I2sSet].stInteCfg.u8ShortFF;
    DBG_INFO(4508, "MHAL_AUDIO_AI_If_Setting enAiIf[%d] bDetailNeed[%d] bWsFmt[%d] bWsInv[%d] nWsWidth[%d] bBckInv[%d] nShortFF[%d].\n", enMhalIf, stI2sCfg.bDetailNeed, stI2sCfg.bWsFmt,
             stI2sCfg.bWsInv, stI2sCfg.nWsWidth, stI2sCfg.bBckInv, stI2sCfg.nShortFF);
    if (MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_If_Setting(enMhalIf, &stI2sCfg) != MI_SUCCESS)
    {
        DBG_ERR(4515, "If[%d] MHAL_AUDIO_AI_If_Setting failed.\n", enMhalIf);
        CamOsMemset(szIf, 0, sizeof(szIf));
        MI_AI_IMPL_IfToStr(enAiIf, szIf, sizeof(szIf));
        DBG_ERR(4518, "MI AI failed to set config to %s.\n", szIf);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    g_aI2sRxConfig[s32I2sSet].stExteCfg = *pstConfig;
    _MI_AI_IMPL_UpdateIfStatus(enAiIf, E_MI_AI_IF_STATUS_CONFIGURED, FALSE);
    DBG_INFO(4524, "MI AI device set inf[%d] setting successfully.\n", enAiIf);
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_GetI2sConfig(MI_AI_If_e enAiIf, MI_AUDIO_I2sConfig_t *pstConfig)
{
    MI_S32 s32I2sSet;

    AI_CHECK_IF(4539, enAiIf);
    AI_CHECK_I2S_IF(enAiIf);
    AI_CHECK_PTR(4541, pstConfig);
    s32I2sSet = MI_AI_IMPL_I2sIfToI2sSet(enAiIf);
    if (s32I2sSet == -1)
    {
        DBG_ERR(4546, "MI AI device can not identify this interface[%d].\n", enAiIf);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    *pstConfig = g_aI2sRxConfig[s32I2sSet].stExteCfg;
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_GetChnGrpBufInfo(MI_U16 u16DevId, MI_BOOL *pbInterleaved, MI_AUDIO_Format_e *penFormat, MI_U8 *pu8TotalChnCntOfBuf, MI_U8 *pu8IfChnCntOfBuf, MI_U8 *pu8EchoChnCntOfBuf)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;

    AI_CHECK_DEV(4568, u16DevId);
    AI_CHECK_PTR(4569, pbInterleaved);
    AI_CHECK_PTR(4570, penFormat);
    AI_CHECK_PTR(4571, pu8TotalChnCntOfBuf);
    AI_CHECK_PTR(4572, pu8IfChnCntOfBuf);
    AI_CHECK_PTR(4573, pu8EchoChnCntOfBuf);
    pDevImplStatus = &g_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    *pbInterleaved = pDevImplStatus->stDevAttr.bInterleaved;
    *penFormat     = pDevImplStatus->stDevAttr.enFormat;
    switch (pDevImplStatus->enEchoAmount)
    {
        case E_MI_AI_ECHO_NONE:
            *pu8TotalChnCntOfBuf = *pu8IfChnCntOfBuf = MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
            *pu8EchoChnCntOfBuf                      = 0;
            break;
        case E_MI_AI_ECHO_PART:
            *pu8IfChnCntOfBuf    = MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
            *pu8EchoChnCntOfBuf  = AI_ECHO_CHN_NUM;
            *pu8TotalChnCntOfBuf = *pu8IfChnCntOfBuf + AI_ECHO_CHN_NUM;
            break;
        case E_MI_AI_ECHO_ALL:
            *pu8EchoChnCntOfBuf  = MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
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

    AI_CHECK_DEV(4617, u16DevId);
    AI_CHECK_CHNGRP(4618, u16DevId, u8ChnGrpIdx);
    AI_CHECK_PTR(4619, pbChnGrpEnable);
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
    AI_CHECK_IF(4647, enAiIf);
    DBG_INFO(4649, "MI_AI_IMPL_MhalSetIfMute enAiIf[%d] bLeftEnable[%d] bRightEnable[%d].\n", enAiIf, bLeftMute, bRightMute);
    if (MI_AI_IMPL_MhalSetIfMute(enAiIf, bLeftMute, bRightMute) != MI_SUCCESS)
    {
        DBG_ERR(4653, "If[%d] MI_AI_IMPL_MhalSetIfMute failed.\n", enAiIf);
        DBG_ERR(4654, "MI AI device failed to inf mute.\n");
        return MI_AI_ERR_BUSY;
    }
    DBG_INFO(4658, "MI AI device set inf mute successfully.\n");
    g_aIfInfo[enAiIf].stMute.bLeftMute  = bLeftMute;
    g_aIfInfo[enAiIf].stMute.bRightMute = bRightMute;
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_GetIfMute(MI_AI_If_e enAiIf, MI_BOOL *pbLeftMute, MI_BOOL *pbRightMute)
{
    AI_CHECK_IF(4674, enAiIf);
    AI_CHECK_PTR(4675, pbLeftMute);
    AI_CHECK_PTR(4676, pbRightMute);
    *pbLeftMute  = g_aIfInfo[enAiIf].stMute.bLeftMute;
    *pbRightMute = g_aIfInfo[enAiIf].stMute.bRightMute;
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_OpenWithCfgFile(MI_U16 u16DevId, MI_U8 *pu8Path)
{
    MI_AI_Attr_t             stAttr                             = {0};
    MI_AI_If_e               aenAiIfs[AI_MAX_IF_SLOT]           = {0};
    MI_U8                    u8AiIfCnt                          = 0;
    MI_AUDIO_I2sConfig_t     astI2sConfig[AI_I2S_SET_NUM]       = {0};
    MI_S32                   as32ParseRet[AI_MAX_I2S_RX_NUM];
    MI_BOOL                  abUseI2sRx[AI_MAX_I2S_RX_NUM]      = {0};
    _MI_AI_UserCfgMiscInfo_t stMiscInfo;
    cJSON                   *pRootObj;
    MI_S32                   s32Ret;
    MI_U8                    i;
    MI_U8                    j;

    AI_CHECK_DEV(4711, u16DevId);
    AI_CHECK_PTR(4712, pu8Path);
    pRootObj = mi_common_CjsonLoad((const char *)pu8Path);
    if (pRootObj == NULL)
    {
        DBG_ERR(4721, "MI AI device %d failed to load config file[%s].\n", u16DevId, pu8Path);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    s32Ret = _MI_AI_IMPL_ParseDevAttrFromCfgFile(pRootObj, &stAttr);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4729, "MI AI device %d failed to parse device attr from config file[%s].\n", u16DevId, pu8Path);
        goto exit;
    }
    DBG_INFO(4732, "Dev%d enFormat[%d] enSoundMode[%d] enSampleRate[%d] u32PeriodSize[%d] bInterleaved[%d].\n", u16DevId, stAttr.enFormat, stAttr.enSoundMode, stAttr.enSampleRate,
             stAttr.u32PeriodSize, stAttr.bInterleaved);
    if (_MI_AI_IMPL_ParseIfFromCfgFile(pRootObj, aenAiIfs, &u8AiIfCnt) != MI_SUCCESS)
    {
        DBG_ERR(4742, "MI AI device %d failed to find \"DEV:aenAiIfs\" in config file[%s].\n", u16DevId, pu8Path);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto exit;
    }
    if (!_MI_AI_IMPL_CheckIfsAttachToDevice(u16DevId, aenAiIfs, u8AiIfCnt))
    {
        DBG_ERR(4750, "MI AI device %d can not support this interface array.\n", u16DevId);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto exit;
    }
    for (i = 0; i < AI_MAX_I2S_RX_NUM; i++)
    {
        as32ParseRet[i] = _MI_AI_IMPL_ParseI2sRxAttrFromCfgFile(pRootObj, i, &astI2sConfig[i]);
    }
    CamOsMemset(&stMiscInfo, 0, sizeof(stMiscInfo));
    if (_MI_AI_IMPL_ParseUserMiscInfoFromCfgFile(pRootObj, &stMiscInfo) != MI_SUCCESS)
    {
        DBG_ERR(4771, "MI AI device %d failed to parser \"MISC:xxx\" in config file[%s].\n", u16DevId, pu8Path);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto exit;
    }
    CamOsMemcpy(&g_pImplStatus[u16DevId].stUserCfgMiscInfo, &stMiscInfo, sizeof(stMiscInfo));
    s32Ret = MI_AI_IMPL_Open(u16DevId, &stAttr);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    for (i = 0; i < u8AiIfCnt; i++)
    {
        for (j = 0; j < AI_MAX_I2S_RX_NUM; j++)
        {
            if (_MI_AI_IMPL_IsIfInI2sRxSet(aenAiIfs[i], j) && as32ParseRet[j] == MI_SUCCESS)
            {
                DBG_INFO(4794, "Dev%d I2sRx[%d] enMode[%d] enBitWidth[%d] enFormat[%d] enSampleRate[%d]                         enMclk[%d] bSyncClock[%d] u32TdmSlots[%d].\n", u16DevId, j, astI2sConfig[j].enMode,
                         astI2sConfig[j].enBitWidth, astI2sConfig[j].enFormat, astI2sConfig[j].enSampleRate, astI2sConfig[j].enMclk, astI2sConfig[j].bSyncClock, astI2sConfig[j].u32TdmSlots);
                abUseI2sRx[j] = TRUE;
            }
        }
    }
    for (j = 0; j < AI_MAX_I2S_RX_NUM; j++)
    {
        if (abUseI2sRx[j])
        {
            s32Ret = MI_AI_IMPL_SetI2sConfig(_MI_AI_IMPL_GetI2sRxIfFromI2sRxSet(j), &astI2sConfig[j]);
            if (s32Ret != MI_SUCCESS)
            {
                goto exit;
            }
        }
    }
    s32Ret = MI_AI_IMPL_AttachIf(u16DevId, aenAiIfs, u8AiIfCnt);

exit:
    mi_common_CjsonDelete(pRootObj);
    return s32Ret;
}
