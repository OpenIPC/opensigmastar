#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/slab.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/interrupt.h>
#include <linux/seq_file.h>
#include <linux/moduleparam.h>
#include <linux/err.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include "cam_sysfs.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_ai_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_ai_datatype_internal.h"
#include "mi_syscfg_datatype.h"
#include "mhal_audio_datatype.h"
#include "mi_print.h"
#include "mhal_audio.h"
#include "mi_syscfg.h"
#include "mi_sys_debug.h"
#include "mi_ai_impl.h"

#define MI_AI_MAX_DEV_NUM (6)
#define MI_AI_MAX_CHN_NUM (8)
#define MI_AI_TIMER_NUM   (3)

#define MI_AI_CHECK_DEVID(line, AiDevId)                                         \
    if ((AiDevId) < 0 || (AiDevId) >= MI_AI_MAX_DEV_NUM)                         \
    {                                                                            \
        DBG_ERR(line, "AiDevId is invalid! AiDevId = %u.\n", AiDevId);           \
        return MI_AI_ERR_INVALID_DEVID;                                          \
    }
#define MI_AI_CHECK_CHNID(line, AiDevId, AiChn)                                               \
    if ((AiChn) < 0 || (AiChn) >= _gastAiDevInfo[AiDevId].stDevAttr.u32ChnCnt)                \
    {                                                                                         \
        DBG_ERR(line, "Aichn is invalid! Aichn = %u.\n", AiChn);                              \
        return MI_AI_ERR_INVALID_CHNID;                                                       \
    }
#define MI_AI_CHECK_POINTER(line, ptr)                                \
    if (NULL == (ptr))                                                \
    {                                                                 \
        DBG_ERR(line, "Invalid parameter! NULL pointer.\n");          \
        return MI_AI_ERR_NULL_PTR;                                    \
    }
#define MI_AI_CHECK_BITWIDTH(line, eBitwidth)                         \
    if (E_MI_AUDIO_BIT_WIDTH_16 != (eBitwidth))                       \
    {                                                                 \
        DBG_ERR(line, "Bit width is illegal!\n");                     \
        return MI_AI_ERR_ILLEGAL_PARAM;                               \
    }
#define MI_AI_CHECK_SAMPLERATE(line, eSamplerate)                                                                 \
    if ((E_MI_AUDIO_SAMPLE_RATE_8000 != (eSamplerate)) && (E_MI_AUDIO_SAMPLE_RATE_16000 != (eSamplerate))         \
        && (E_MI_AUDIO_SAMPLE_RATE_32000 != (eSamplerate)) && (E_MI_AUDIO_SAMPLE_RATE_48000 != (eSamplerate)))    \
    {                                                                                                             \
        DBG_ERR(line, "Sample Rate is illegal = %u.\n", eSamplerate);                                             \
        return MI_AI_ERR_ILLEGAL_PARAM;                                                                           \
    }
#define MI_AI_TRANS_BITWIDTH_TO_BYTE(line, eBitwidth, u32Byte)                    \
    do                                                                            \
    {                                                                             \
        switch (eBitwidth)                                                        \
        {                                                                         \
            case E_MI_AUDIO_BIT_WIDTH_16:                                         \
                u32Byte = 2;                                                      \
                break;                                                            \
            case E_MI_AUDIO_BIT_WIDTH_24:                                         \
                u32Byte = 4;                                                      \
                break;                                                            \
            default:                                                              \
                u32Byte = 0;                                                      \
                DBG_ERR(line, "BitWidth is illegal = %u.\n", eBitwidth);          \
                break;                                                            \
        }                                                                         \
    } while (0)
#define MI_AI_DEST_BUG_ON(line, exp)                                                                               \
    do                                                                                                             \
    {                                                                                                              \
        if ((void *)(exp) < (void *)pstOutputBufInfo->stRawData.pVirAddr)                                          \
            MI_SYS_BUG_TEXT(line, "(void*)" #exp " < (void*)pstOutputBufInfo->stRawData.pVirAddr");                \
        if ((void *)(exp) >= ((void *)pstOutputBufInfo->stRawData.pVirAddr + pstOutputBufInfo->stRawData.u32BufSize)) \
            MI_SYS_BUG_TEXT(line, "(void*)" #exp " >= ((void*)pstOutputBufInfo->stRawData.pVirAddr + pstOutputBufInfo->stRawData.u32BufSize)"); \
    } while (0)
#define MI_AI_SRC_BUG_ON(line, exp)                                                                                \
    do                                                                                                             \
    {                                                                                                              \
        if ((void *)(exp) < (void *)pstAiDevInfo->pu8TempBufAddr)                                                  \
            MI_SYS_BUG_TEXT(line, "(void*)" #exp " < (void*)pstAiDevInfo->pu8TempBufAddr");                        \
        if ((void *)(exp) >= ((void *)pstAiDevInfo->pu8TempBufAddr + pstAiDevInfo->u32TmpBufSize))                 \
            MI_SYS_BUG_TEXT(line, "(void*)" #exp " >= ((void*)pstAiDevInfo->pu8TempBufAddr + pstAiDevInfo->u32TmpBufSize)"); \
    } while (0)

int DmaBufferSize   = 0;
module_param(DmaBufferSize, int, 0644);

static _MI_AI_DevInfo_t _gastAiDevInfo[MI_AI_MAX_DEV_NUM] = {
    {.astChanInfo = {[1] = {.s32ChnId = 1}}},
    {.astChanInfo = {[1] = {.s32ChnId = 1}, [2] = {.s32ChnId = 2}, [3] = {.s32ChnId = 3}}},
    {.astChanInfo = {[1] = {.s32ChnId = 1}, [2] = {.s32ChnId = 2}, [3] = {.s32ChnId = 3}, [4] = {.s32ChnId = 4},
                     [5] = {.s32ChnId = 5}, [6] = {.s32ChnId = 6}, [7] = {.s32ChnId = 7}}},
    {.astChanInfo = {[1] = {.s32ChnId = 1}}},
    {.astChanInfo = {[1] = {.s32ChnId = 1}, [2] = {.s32ChnId = 2}, [3] = {.s32ChnId = 3}}},
    {.astChanInfo = {[1] = {.s32ChnId = 1}, [2] = {.s32ChnId = 2}, [3] = {.s32ChnId = 3}}},
};
static _MI_AI_DumpMhalChnInfo_t _gastAiDumpMhalChnInfo[MI_AI_MAX_DEV_NUM];
static _MI_AI_DumpPcmInfo_t _gastAiDumpInfo[MI_AI_MAX_DEV_NUM];

/* A timer sets itself again: stopping needs a flag, and a lock the timer function holds while it runs. */
static DEFINE_SPINLOCK(ai_timer_lock);
static bool ai_timer_run[MI_AI_MAX_DEV_NUM];

struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *);
struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);

static inline void _MI_AI_CHECK_XRUN(MI_U32 AiDevId)
{
    MI_S32 s32Ret;

    if (MHAL_AUDIO_IsPcmInXrun(AiDevId))
    {
        s32Ret = MHAL_AUDIO_StartPcmIn(AiDevId);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_WRN(365, "MHAL_AUDIO_StartPcmIn error=%d!!!\n", s32Ret);
        }
        DBG_WRN(367, "XRUN!!!\n");
    }
}

static MI_S32 _MI_AI_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32i;
    _MI_AI_DevInfo_t *pstAiDevInfo = (_MI_AI_DevInfo_t *)pUsrData;
    MI_BOOL bSyncClock;
    MI_U8 szDevName[15]       = {0};
    MI_U8 szI2sWorkMode[15] = {0};
    MI_U8 szBitWidth[15]    = {0};
    MI_U8 szSoundMode[15]   = {0};
    MI_U8 szI2sFmt[15]      = {0};
    MI_U8 szI2sMclk[15]     = {0};
    MI_U32 u32SampleRate       = pstAiDevInfo->stDevAttr.eSamplerate;
    MI_U32 u32PtNumPerFrm      = pstAiDevInfo->stDevAttr.u32PtNumPerFrm;
    MI_U32 u32WriteTotalFrmCnt = 0;
    MI_U32 u32ChnCnt           = pstAiDevInfo->stDevAttr.u32ChnCnt;

    switch (u32DevId)
    {
        case 0:
            strcpy(szDevName, "Amic");
            break;
        case 1:
            strcpy(szDevName, "Dmic");
            break;
        case 2:
            strcpy(szDevName, "I2sRx");
            break;
        case 3:
            strcpy(szDevName, "LineIn");
            break;
        case 4:
            strcpy(szDevName, "Amic+I2sRx");
            break;
        case 5:
            strcpy(szDevName, "Dmic+I2sRx");
            break;
        default:
            strcpy(szDevName, "default");
            break;
    }

    switch (pstAiDevInfo->stDevAttr.eWorkmode)
    {
        case E_MI_AUDIO_MODE_I2S_MASTER:
            strcpy(szI2sWorkMode, "i2s-mas");
            break;
        case E_MI_AUDIO_MODE_I2S_SLAVE:
            strcpy(szI2sWorkMode, "i2s-sla");
            break;
        case E_MI_AUDIO_MODE_TDM_MASTER:
            strcpy(szI2sWorkMode, "tdm-mas");
            break;
        case E_MI_AUDIO_MODE_TDM_SLAVE:
            strcpy(szI2sWorkMode, "tdm-sla");
            break;
        default:
            strcpy(szI2sWorkMode, "not-set");
            break;
    }

    if (E_MI_AUDIO_BIT_WIDTH_16 == pstAiDevInfo->stDevAttr.eBitwidth)
    {
        strcpy(szBitWidth, "16bit");
    }
    else if (E_MI_AUDIO_BIT_WIDTH_24 == pstAiDevInfo->stDevAttr.eBitwidth)
    {
        strcpy(szBitWidth, "24bit");
    }
    else
    {
        strcpy(szBitWidth, "not-set");
    }

    if (E_MI_AUDIO_SOUND_MODE_MONO == pstAiDevInfo->stDevAttr.eSoundmode)
    {
        strcpy(szSoundMode, "mono");
    }
    else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAiDevInfo->stDevAttr.eSoundmode)
    {
        strcpy(szSoundMode, "stereo");
    }
    else if (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAiDevInfo->stDevAttr.eSoundmode)
    {
        strcpy(szSoundMode, "queue");
    }
    else
    {
        strcpy(szSoundMode, "not-set");
    }

    for (s32i = 0; s32i < u32ChnCnt; s32i++)
    {
        if (pstAiDevInfo->astChanInfo[s32i].bChanEnable)
        {
            u32WriteTotalFrmCnt += pstAiDevInfo->astChanInfo[s32i].u32ReadTotalFrmCnt;
        }
    }

    switch (pstAiDevInfo->stDevAttr.WorkModeSetting.stI2sConfig.eFmt)
    {
        case E_MI_AUDIO_I2S_FMT_I2S_MSB:
            strcpy(szI2sFmt, "I2S-MSB");
            break;
        case E_MI_AUDIO_I2S_FMT_LEFT_JUSTIFY_MSB:
            strcpy(szI2sFmt, "LEFT-MSB");
            break;
        default:
            strcpy(szI2sFmt, "not-set");
            break;
    }

    switch (pstAiDevInfo->stDevAttr.WorkModeSetting.stI2sConfig.eMclk)
    {
        case E_MI_AUDIO_I2S_MCLK_0:
            strcpy(szI2sMclk, "disable");
            break;
        case E_MI_AUDIO_I2S_MCLK_12_288M:
            strcpy(szI2sMclk, "12.228M");
            break;
        case E_MI_AUDIO_I2S_MCLK_16_384M:
            strcpy(szI2sMclk, "16.384M");
            break;
        case E_MI_AUDIO_I2S_MCLK_18_432M:
            strcpy(szI2sMclk, "18.432M");
            break;
        case E_MI_AUDIO_I2S_MCLK_24_576M:
            strcpy(szI2sMclk, "24.576M");
            break;
        case E_MI_AUDIO_I2S_MCLK_24M:
            strcpy(szI2sMclk, "24M");
            break;
        case E_MI_AUDIO_I2S_MCLK_48M:
            strcpy(szI2sMclk, "48M");
            break;
        default:
            strcpy(szI2sMclk, "not-set");
            break;
    }

    bSyncClock = pstAiDevInfo->stDevAttr.WorkModeSetting.stI2sConfig.bSyncClock;

    handle.OnPrintOut(handle, "\n======================================Private AI%d Info ======================================\n", u32DevId);
    handle.OnPrintOut(handle, "-----Start AI Dev%d Attr---------------------------------------------------------------\n", u32DevId);
    handle.OnPrintOut(handle, "AiDev       SampR  BitWidth  SoundMod  PtNumPerFrm  TotalReadFrmCnt  ChnCnt\n");
    handle.OnPrintOut(handle, "%-10s  %-5d  %-8s  %-8s  %-11d  %-15d  %-6d\n", szDevName, u32SampleRate, szBitWidth, szSoundMode,
                      u32PtNumPerFrm, u32WriteTotalFrmCnt, u32ChnCnt);
    handle.OnPrintOut(handle, "I2sMode   I2sMclk   I2sFmt    bI2sSync\n");
    handle.OnPrintOut(handle, "%-8s  %-8s  %-8s  %-8d\n", szI2sWorkMode, szI2sMclk, szI2sFmt, bSyncClock);
    handle.OnPrintOut(handle, "\n");

    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret                  = MI_SUCCESS;
    _MI_AI_DevInfo_t *pstAiDevInfo = (_MI_AI_DevInfo_t *)pUsrData;
    _MI_AI_ChanInfo_t *pstChanInfo;
    MI_AI_CHN AiChn;
    MI_U32 u32Iidx;
    MI_S32 s32FointGain, s32RearGain;
    MI_U8 szDevName[15] = {0};
    MI_U32 u32ReadTotalFrmCnt;
    MI_BOOL bEnableChn;
    MI_U32 u32ChnCnt = pstAiDevInfo->stDevAttr.u32ChnCnt;
    MI_BOOL bMute;
    MI_S32 s32j;
    MI_BOOL bResampleEnable;
    MI_AUDIO_SampleRate_e eInResampleRate = pstAiDevInfo->stDevAttr.eSamplerate;
    MI_AUDIO_SampleRate_e eOutResampleRate;
    MI_BOOL bVqeEnable;
    MI_AI_VqeConfig_t *pstAiVqeConfig;
    MI_U8 szAnrSpeed[15] = {0};
    MI_BOOL bAencEnable;
    MI_AI_AencConfig_t *pstAiAencConfig;
    MI_U8 szAencMode[15] = {0};
    MI_BOOL bAedEnable;
    MI_AI_AedConfig_t *pstAiAedConfig;
    MI_U8 szAedSensitivity[15] = {0};
    MI_BOOL bEnableSsl;
    MI_AI_SslInitAttr_t *pstSslInitAttr;
    MI_AI_SslConfigAttr_t *pstSslConfigAttr;
    MI_BOOL bEnableBf;
    MI_AI_BfInitAttr_t *pstBfInitAttr;
    MI_AI_BfConfigAttr_t *pstBfConfigAttr;
    MI_BOOL bSetBfDoa;
    MI_S32 s32BfDoa;

    switch (u32DevId)
    {
        case 0:
            strcpy(szDevName, "Amic");
            break;
        case 1:
            strcpy(szDevName, "Dmic");
            break;
        case 2:
            strcpy(szDevName, "I2sRx");
            break;
        case 3:
            strcpy(szDevName, "LineIn");
            break;
        case 4:
            strcpy(szDevName, "Amic+I2sRx");
            break;
        case 5:
            strcpy(szDevName, "Dmic+I2sRx");
            break;
        default:
            strcpy(szDevName, "default");
            break;
    }

    for (u32Iidx = 0; u32Iidx < u32ChnCnt; u32Iidx++)
    {
        pstChanInfo = &pstAiDevInfo->astChanInfo[u32Iidx];
        MI_SYS_BUG_ON(656, NULL == pstChanInfo);

        AiChn              = pstChanInfo->s32ChnId;
        u32ReadTotalFrmCnt = pstChanInfo->u32ReadTotalFrmCnt;
        s32FointGain       = pstChanInfo->stChnParam.stChnGain.s16FrontGain;
        s32RearGain        = pstChanInfo->stChnParam.stChnGain.s16RearGain;
        bEnableChn         = pstChanInfo->bChanEnable;
        bMute              = pstChanInfo->bMute;
        bResampleEnable    = pstChanInfo->bResampleEnable;
        eOutResampleRate   = pstChanInfo->eOutResampleRate;
        bVqeEnable         = pstChanInfo->bVqeEnable;
        pstAiVqeConfig     = &pstChanInfo->stAiVqeConfig;
        bAencEnable        = pstChanInfo->bAencEnable;
        pstAiAencConfig    = &pstChanInfo->stAiAencConfig;
        bAedEnable         = pstChanInfo->bAedEnable;
        pstAiAedConfig     = &pstChanInfo->stAiAedConfig;
        bEnableSsl         = pstChanInfo->bSslEnable;
        pstSslInitAttr     = &pstChanInfo->stAiSslInitAttr;
        pstSslConfigAttr   = &pstChanInfo->stAiSslConfigAttr;
        bEnableBf          = pstChanInfo->bBfEnable;
        pstBfInitAttr      = &pstChanInfo->stAiBfInitAttr;
        pstBfConfigAttr    = &pstChanInfo->stAiBfConfigAttr;
        bSetBfDoa          = pstChanInfo->bSetBfDoa;
        s32BfDoa           = pstChanInfo->s32BfDoa;

        handle.OnPrintOut(handle, "-----Start AI CHN%d STATUS------------------------------------------------------------\n", AiChn);
        handle.OnPrintOut(handle, "AiDev       AiChn  bChnEnable  Volume      ReadFrmCnt  bMute\n");
        handle.OnPrintOut(handle, "%-10s  %-5d  %-10d  (%-4d,%-4d)  %-10d  %5d\n", szDevName, AiChn, bEnableChn, s32FointGain,
                          s32RearGain, u32ReadTotalFrmCnt, bMute);

        handle.OnPrintOut(handle, "-----AI CHN%d SRC STATUS------------------------------------------------------------\n", AiChn);
        handle.OnPrintOut(handle, "AiDev       AiChn  bReSmp  InSampR  OutSampR\n");
        handle.OnPrintOut(handle, "%-10s  %-5d  %-6d  %-7d  %-8d\n", szDevName, AiChn, bResampleEnable, eInResampleRate, eOutResampleRate);

        handle.OnPrintOut(handle, "-----AI CHN%d VQE STATUS--------------------------------------------------------------\n", AiChn);
        handle.OnPrintOut(handle, "AiDev       AiChn  bVqe\n");
        handle.OnPrintOut(handle, "%-10s  %-5d  %-4d\n", szDevName, AiChn, bVqeEnable);

        if (E_MI_AUDIO_NR_SPEED_LOW == pstAiVqeConfig->stAnrCfg.eNrSpeed)
        {
            strcpy(szAnrSpeed, "speed-low");
        }
        else if (E_MI_AUDIO_NR_SPEED_MID == pstAiVqeConfig->stAnrCfg.eNrSpeed)
        {
            strcpy(szAnrSpeed, "speed-mid");
        }
        else if (E_MI_AUDIO_NR_SPEED_HIGH == pstAiVqeConfig->stAnrCfg.eNrSpeed)
        {
            strcpy(szAnrSpeed, "speed-high");
        }
        else
        {
            strcpy(szAnrSpeed, "speed-notset");
        }

        if (E_MI_AUDIO_AENC_TYPE_G711A == pstAiAencConfig->eAencType)
        {
            strcpy(szAencMode, "g711a");
        }
        else if (E_MI_AUDIO_AENC_TYPE_G711U == pstAiAencConfig->eAencType)
        {
            strcpy(szAencMode, "g711u");
        }
        else if ((E_MI_AUDIO_AENC_TYPE_G726 == pstAiAencConfig->eAencType) && (E_MI_AUDIO_G726_MODE_16 == pstAiAencConfig->stAencG726Cfg.eG726Mode))
        {
            strcpy(szAencMode, "g726_16");
        }
        else if ((E_MI_AUDIO_AENC_TYPE_G726 == pstAiAencConfig->eAencType) && (E_MI_AUDIO_G726_MODE_24 == pstAiAencConfig->stAencG726Cfg.eG726Mode))
        {
            strcpy(szAencMode, "g726_24");
        }
        else if ((E_MI_AUDIO_AENC_TYPE_G726 == pstAiAencConfig->eAencType) && (E_MI_AUDIO_G726_MODE_32 == pstAiAencConfig->stAencG726Cfg.eG726Mode))
        {
            strcpy(szAencMode, "g726_32");
        }
        else if ((E_MI_AUDIO_AENC_TYPE_G726 == pstAiAencConfig->eAencType) && (E_MI_AUDIO_G726_MODE_40 == pstAiAencConfig->stAencG726Cfg.eG726Mode))
        {
            strcpy(szAencMode, "g726_40");
        }
        else
        {
            strcpy(szAencMode, "aenc-notset");
        }

        handle.OnPrintOut(handle, "-----AI CHN%d ANR STATUS------------------------------------------------------\n", AiChn);
        handle.OnPrintOut(handle, "AiDev       AiChn  bAnr  AlgorithmMode  Speed       Intensity  SmoothLevel\n");
        handle.OnPrintOut(handle, "%-10s  %-5d  %-4d  %-13d  %-10s  %-9d  %-11d\n", szDevName, AiChn, pstAiVqeConfig->bAnrOpen,
                          pstAiVqeConfig->stAnrCfg.eMode, szAnrSpeed, pstAiVqeConfig->stAnrCfg.u32NrIntensity,
                          pstAiVqeConfig->stAnrCfg.u32NrSmoothLevel);

        handle.OnPrintOut(handle, "-----AI CHN%d Eq STATUS------------------------------------------------------\n", AiChn);
        handle.OnPrintOut(handle, "AiDev       AiChn  bEq  AlgorithmMode\n");
        handle.OnPrintOut(handle, "%-10s  %-5d  %-3d  %-13d\n", szDevName, AiChn, pstAiVqeConfig->bEqOpen, pstAiVqeConfig->stEqCfg.eMode);
        handle.OnPrintOut(handle, "EqGainDb:\n");
        for (s32j = 0; s32j < sizeof(pstAiVqeConfig->stEqCfg.s16EqGainDb) / sizeof(pstAiVqeConfig->stEqCfg.s16EqGainDb[0]); s32j++)
        {
            if ((0 == s32j % 10) && (0 != s32j))
            {
                handle.OnPrintOut(handle, "\n");
            }
            handle.OnPrintOut(handle, "%-5d  ", pstAiVqeConfig->stEqCfg.s16EqGainDb[s32j]);
        }
        handle.OnPrintOut(handle, "\n");

        handle.OnPrintOut(handle, "-----AI CHN%d Hpf STATUS-------------------------------------------------------\n", AiChn);
        handle.OnPrintOut(handle, "AiDev       AiChn  bHpf  AlgorithmMode  HpfFreq  \n");
        handle.OnPrintOut(handle, "%-10s  %-5d  %-4d  %-13d  %-7d  \n", szDevName, AiChn, pstAiVqeConfig->bHpfOpen,
                          pstAiVqeConfig->stHpfCfg.eMode, pstAiVqeConfig->stHpfCfg.eHpfFreq);

        handle.OnPrintOut(handle, "-----AI CHN%d Agc STATUS------------------------------------------------------\n", AiChn);
        handle.OnPrintOut(handle, "AiDev       AiChn  bAgc  AlgorithmMode  AttackTime  ReleaseTime  DropGainMax  \n");
        handle.OnPrintOut(handle, "%-10s  %-5d  %-4d  %-13d  %-10d  %-11d  %-11d   \n", szDevName, AiChn, pstAiVqeConfig->bAgcOpen,
                          pstAiVqeConfig->stAgcCfg.eMode, pstAiVqeConfig->stAgcCfg.u32AttackTime,
                          pstAiVqeConfig->stAgcCfg.u32ReleaseTime, pstAiVqeConfig->stAgcCfg.u32DropGainMax);
        handle.OnPrintOut(handle, "Input Compression ratio:\n");
        for (s32j = 0; s32j < sizeof(pstAiVqeConfig->stAgcCfg.s16Compression_ratio_input) / sizeof(pstAiVqeConfig->stAgcCfg.s16Compression_ratio_input[0]); s32j++)
        {
            handle.OnPrintOut(handle, "-%5d  ", pstAiVqeConfig->stAgcCfg.s16Compression_ratio_input[s32j]);
        }
        handle.OnPrintOut(handle, "\n");
        handle.OnPrintOut(handle, "Output Compression ratio:\n");
        for (s32j = 0; s32j < sizeof(pstAiVqeConfig->stAgcCfg.s16Compression_ratio_output) / sizeof(pstAiVqeConfig->stAgcCfg.s16Compression_ratio_output[0]); s32j++)
        {
            handle.OnPrintOut(handle, "%5d  ", pstAiVqeConfig->stAgcCfg.s16Compression_ratio_output[s32j]);
        }
        handle.OnPrintOut(handle, "\n");
        handle.OnPrintOut(handle, "GainInit  GainMin  GainMax  NoiseGateAttenuationDb  NoiseGateDb  TargetLevelDb  \n");
        handle.OnPrintOut(handle, "%-8d  %-7d  %-7d  %-22d  %-11d  %-13d  \n", pstAiVqeConfig->stAgcCfg.stAgcGainInfo.s32GainInit,
                          pstAiVqeConfig->stAgcCfg.stAgcGainInfo.s32GainMin, pstAiVqeConfig->stAgcCfg.stAgcGainInfo.s32GainMax,
                          pstAiVqeConfig->stAgcCfg.u32NoiseGateAttenuationDb, pstAiVqeConfig->stAgcCfg.s32NoiseGateDb,
                          pstAiVqeConfig->stAgcCfg.s32TargetLevelDb);

        handle.OnPrintOut(handle, "-----AI CHN%d AEC STATUS-------------------------------------------------------\n", AiChn);
        handle.OnPrintOut(handle, "AiDev       AiChn  bAec  bNoise  DelaySample\n");
        handle.OnPrintOut(handle, "%-10s  %-5d  %-4d  %-6d  %-11d\n", szDevName, AiChn, pstAiVqeConfig->bAecOpen,
                          pstAiVqeConfig->stAecCfg.bComfortNoiseEnable, pstAiVqeConfig->stAecCfg.s16DelaySample);
        handle.OnPrintOut(handle, "Aec freq:");
        for (s32j = 0; s32j < sizeof(pstAiVqeConfig->stAecCfg.u32AecSupfreq) / sizeof(pstAiVqeConfig->stAecCfg.u32AecSupfreq[0]); s32j++)
        {
            handle.OnPrintOut(handle, "%-4d", pstAiVqeConfig->stAecCfg.u32AecSupfreq[s32j]);
        }
        handle.OnPrintOut(handle, "\n");
        handle.OnPrintOut(handle, "Aec Intensity:");
        for (s32j = 0; s32j < sizeof(pstAiVqeConfig->stAecCfg.u32AecSupIntensity) / sizeof(pstAiVqeConfig->stAecCfg.u32AecSupIntensity[0]); s32j++)
        {
            handle.OnPrintOut(handle, "%-4d", pstAiVqeConfig->stAecCfg.u32AecSupIntensity[s32j]);
        }
        handle.OnPrintOut(handle, "\n");

        handle.OnPrintOut(handle, "-----AI CHN%d Aenc STATUS------------------------------------------------------\n", AiChn);
        handle.OnPrintOut(handle, "AiDev       AiChn  bAenc  AencType\n");
        handle.OnPrintOut(handle, "%-10s  %-5d  %-5d  %-8s\n", szDevName, AiChn, bAencEnable, szAencMode);

        if (E_MI_AUDIO_AED_SEN_LOW == pstAiAedConfig->eSensitivity)
        {
            strcpy(szAedSensitivity, "sen-low");
        }
        else if (E_MI_AUDIO_AED_SEN_MID == pstAiAedConfig->eSensitivity)
        {
            strcpy(szAedSensitivity, "sen-mid");
        }
        else if (E_MI_AUDIO_AED_SEN_HIGH == pstAiAedConfig->eSensitivity)
        {
            strcpy(szAedSensitivity, "sen-high");
        }
        else
        {
            strcpy(szAedSensitivity, "sen-notset");
        }

        handle.OnPrintOut(handle, "-----AI CHN%d Aed STATUS------------------------------------------------------\n", AiChn);
        handle.OnPrintOut(handle, "AiDev       AiChn  bAed  EnableNr  Sensitivity  OperatingPoint  VadThresholdDb  LsdThresholdDb  \n");
        handle.OnPrintOut(handle, "%-10s  %-5d  %-4d  %-8d  %-11s  %-14d  %-14d  %-14d  \n", szDevName, AiChn, bAedEnable,
                          pstAiAedConfig->bEnableNr, szAedSensitivity, pstAiAedConfig->s32OperatingPoint,
                          pstAiAedConfig->s32VadThresholdDb, pstAiAedConfig->s32LsdThresholdDb);

        if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAiDevInfo->stDevAttr.eSoundmode)
        {
            handle.OnPrintOut(handle, "-----AI CHN%d Ssl STATUS------------------------------------------------------\n", AiChn);
            handle.OnPrintOut(handle, "AiDev       AiChn  bSsl  MicDistance  bBfMode  Temperature  NoiseGate  DireFrmNum  \n");
            handle.OnPrintOut(handle, "%-10s  %-5d  %-4d  %-11d  %-7d  %-11d  %-9d  %-9d  \n", szDevName, AiChn, bAedEnable, bEnableSsl,
                              pstSslInitAttr->u32MicDistance, pstSslInitAttr->bBfMode, pstSslConfigAttr->s32Temperature,
                              pstSslConfigAttr->s32NoiseGateDbfs, pstSslConfigAttr->s32DirectionFrameNum);

            handle.OnPrintOut(handle, "-----AI CHN%d Bf STATUS------------------------------------------------------\n", AiChn);
            handle.OnPrintOut(handle, "AiDev       AiChn  bBf  ChnCnt  MicDistance  Temperature  NoiseGate  SupressMode                  NoiseEstimate   outputGain   bSetBfDoa  BfDoa\n");
            handle.OnPrintOut(handle, "%-10s  %-5d  %-3d  %-6d  %-11d  %-11d  %-9d  %-11d  %-13d  (%-4d/%-4d)                  %-9d  %-5d\n",
                              szDevName, AiChn, bEnableBf, pstBfInitAttr->u32ChanCnt, pstBfInitAttr->u32MicDistance,
                              pstBfConfigAttr->s32Temperature, pstBfConfigAttr->s32NoiseGateDbfs, pstBfConfigAttr->s32NoiseSupressionMode,
                              pstBfConfigAttr->s32NoiseEstimation, pstChanInfo->u8BfOutputGainNum, pstChanInfo->u8BfOutputGainDen,
                              bSetBfDoa, s32BfDoa);
        }

        handle.OnPrintOut(handle, "-----End AI Chn%d STATUS-------------------------------------------------------------\n\n", AiChn);
    }

    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_OnDumpOutputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_SYS_BUG_ON(929, handle.OnPrintOut == NULL);
    handle.OnPrintOut(handle, "dump [Path] [ON/on/1, OFF/off/0];                dump pcm data\n");
    handle.OnPrintOut(handle, "dump_mhal_chn [Path] [ON/on/1, OFF/off/0];                dump pcm data\n");
    handle.OnPrintOut(handle, "set_ai_volume [ChnID] [Front Gain] [Rear Gain];  Set AI volume");

    return s32Ret;
}

static MI_S32 _MI_AI_ProcSetAiVolume(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret                  = MI_SUCCESS;
    _MI_AI_DevInfo_t *pstAiDevInfo = (_MI_AI_DevInfo_t *)pUsrData;
    MI_AUDIO_DEV AiDevId           = pstAiDevInfo->AiDevId;
    MI_U8 u8ChnIndex;
    MI_S32 s32FointGain;
    MI_S32 s32RearGain;

    MI_SYS_BUG_ON(946, handle.OnPrintOut == NULL);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        handle.OnPrintOut(handle, "MI_AI Dev%d is disable.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (4 == argc)
    {
        u8ChnIndex   = CamOsStrtoul(argv[1], NULL, 10);
        s32FointGain = CamOsStrtol(argv[2], NULL, 10);
        s32RearGain  = CamOsStrtol(argv[3], NULL, 10);

        if (0 == AiDevId)
        {
            if (u8ChnIndex > 1)
            {
                handle.OnPrintOut(handle, "Illegal Ai ChnID.Dev%d Only support[0,1].\n", AiDevId);
                handle.OnPrintOut(handle, "set_ai_volume [ChnID] [Front Gain] [Rear Gain].\n");
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
            if ((s32FointGain < 0) || (s32FointGain > 21))
            {
                handle.OnPrintOut(handle, "Illegal Foint Gain.Dev%d Only support[0,21].\n", AiDevId);
                handle.OnPrintOut(handle, "set_ai_volume [ChnID] [Front Gain] [Rear Gain].\n");
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
            if ((s32RearGain < -60) || (s32RearGain > 30))
            {
                handle.OnPrintOut(handle, "Illegal Rear Gain.Dev%d Only support[-60,30].\n", AiDevId);
                handle.OnPrintOut(handle, "set_ai_volume [ChnID] [Front Gain] [Rear Gain].\n");
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
            s32Ret = MHAL_AUDIO_SetAdcGain(AiDevId, s32FointGain, u8ChnIndex);
            if (MI_SUCCESS != s32Ret)
            {
                return s32Ret;
            }
            pstAiDevInfo->astChanInfo[u8ChnIndex].stChnParam.stChnGain.s16FrontGain = s32FointGain;
            s32Ret = MHAL_AUDIO_SetGainIn(AiDevId, s32RearGain, u8ChnIndex);
            if (MI_SUCCESS != s32Ret)
            {
                return s32Ret;
            }
            pstAiDevInfo->astChanInfo[u8ChnIndex].stChnParam.stChnGain.s16RearGain = s32RearGain;
        }
        else if (1 == AiDevId)
        {
            if (u8ChnIndex > 3)
            {
                handle.OnPrintOut(handle, "Illegal Ai ChnID.Dev%d Only                 support[0,1,2,3].\n", AiDevId);
                handle.OnPrintOut(handle, "set_ai_volume [ChnID] [Front Gain] [Rear Gain].\n");
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
            if ((s32FointGain < 0) || (s32FointGain > 4))
            {
                handle.OnPrintOut(handle, "Illegal Foint Gain.Dev%d Only support[0,4].\n", AiDevId);
                handle.OnPrintOut(handle, "set_ai_volume [ChnID] [Front Gain] [Rear Gain].\n");
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
            s32Ret = MHAL_AUDIO_SetDmicGain(AiDevId, s32FointGain, u8ChnIndex);
            if (MI_SUCCESS != s32Ret)
            {
                return s32Ret;
            }
            pstAiDevInfo->astChanInfo[u8ChnIndex].stChnParam.stChnGain.s16FrontGain = s32FointGain;
        }
        else if (2 == AiDevId)
        {
            handle.OnPrintOut(handle, "I2S_Rx doesn't support setting volume.\n");
            return MI_AI_ERR_NOT_SUPPORT;
        }
        else if (3 == AiDevId)
        {
            if (u8ChnIndex > 1)
            {
                handle.OnPrintOut(handle, "Illegal Ai ChnID.Dev%d Only support[0,1].\n", AiDevId);
                handle.OnPrintOut(handle, "set_ai_volume [ChnID] [Front Gain] [Rear Gain].\n");
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
            if ((s32FointGain < 0) || (s32FointGain > 7))
            {
                handle.OnPrintOut(handle, "Illegal Foint Gain.Dev%d Only support[0,7].\n", AiDevId);
                handle.OnPrintOut(handle, "set_ai_volume [ChnID] [Front Gain] [Rear Gain].\n");
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
            if ((s32RearGain < -60) || (s32RearGain > 30))
            {
                handle.OnPrintOut(handle, "Illegal Rear Gain.Dev%d Only support[-60,30].\n", AiDevId);
                handle.OnPrintOut(handle, "set_ai_volume [ChnID] [Front Gain] [Rear Gain].\n");
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
            s32Ret = MHAL_AUDIO_SetAdcGain(AiDevId, s32FointGain, u8ChnIndex);
            if (MI_SUCCESS != s32Ret)
            {
                return s32Ret;
            }
            pstAiDevInfo->astChanInfo[u8ChnIndex].stChnParam.stChnGain.s16FrontGain = s32FointGain;
            s32Ret = MHAL_AUDIO_SetGainIn(AiDevId, s32RearGain, u8ChnIndex);
            if (MI_SUCCESS != s32Ret)
            {
                return s32Ret;
            }
            pstAiDevInfo->astChanInfo[u8ChnIndex].stChnParam.stChnGain.s16RearGain = s32RearGain;
        }
        else if (4 == AiDevId)
        {
            if (u8ChnIndex > 1)
            {
                handle.OnPrintOut(handle, "Illegal Ai ChnID.Dev%d Only support[0,1].\n", AiDevId);
                handle.OnPrintOut(handle, "set_ai_volume [ChnID] [Front Gain] [Rear Gain].\n");
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
            if ((s32FointGain < 0) || (s32FointGain > 21))
            {
                handle.OnPrintOut(handle, "Illegal Foint Gain.Dev%d Only support[0,21].\n", AiDevId);
                handle.OnPrintOut(handle, "set_ai_volume [ChnID] [Front Gain] [Rear Gain].\n");
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
            if ((s32RearGain < -60) || (s32RearGain > 30))
            {
                handle.OnPrintOut(handle, "Illegal Rear Gain.Dev%d Only support[-60,30].\n", AiDevId);
                handle.OnPrintOut(handle, "set_ai_volume [ChnID] [Front Gain] [Rear Gain].\n");
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
            s32Ret = MHAL_AUDIO_SetAdcGain(AiDevId, s32FointGain, u8ChnIndex);
            if (MI_SUCCESS != s32Ret)
            {
                return s32Ret;
            }
            pstAiDevInfo->astChanInfo[u8ChnIndex].stChnParam.stChnGain.s16FrontGain = s32FointGain;
            s32Ret = MHAL_AUDIO_SetGainIn(AiDevId, s32RearGain, u8ChnIndex);
            if (MI_SUCCESS != s32Ret)
            {
                return s32Ret;
            }
            pstAiDevInfo->astChanInfo[u8ChnIndex].stChnParam.stChnGain.s16RearGain = s32RearGain;
        }
        else if (5 == AiDevId)
        {
            if (u8ChnIndex > 1)
            {
                handle.OnPrintOut(handle, "Illegal Ai ChnID.Dev%d Only                 support[0,1].\n", AiDevId);
                handle.OnPrintOut(handle, "set_ai_volume [ChnID] [Front Gain] [Rear Gain].\n");
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
            if ((s32FointGain < 0) || (s32FointGain > 4))
            {
                handle.OnPrintOut(handle, "Illegal Foint Gain.Dev%d Only support[0,4].\n", AiDevId);
                handle.OnPrintOut(handle, "set_ai_volume [ChnID] [Front Gain] [Rear Gain].\n");
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
            s32Ret = MHAL_AUDIO_SetDmicGain(AiDevId, s32FointGain, u8ChnIndex);
            if (MI_SUCCESS != s32Ret)
            {
                return s32Ret;
            }
            pstAiDevInfo->astChanInfo[u8ChnIndex].stChnParam.stChnGain.s16FrontGain = s32FointGain;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Illegal command format.\n");
        handle.OnPrintOut(handle, "set_ai_volume [ChnID] [Foint Gain] [Rear Gain].\n");
        return MI_AI_ERR_NOT_SUPPORT;
    }

    return s32Ret;
}

/* Longest name of a dump file: "/Dev5_Chn7_Stereo_48000.pcm" and the end of the string. */
#define MI_AI_DUMP_NAME_SIZE (28)

/* Protects the dump files: the commands of /proc and MI_AI_Disable against the thread that writes. */
static DEFINE_MUTEX(ai_dump_lock);

static void _MI_AI_CloseDumpFiles(struct file **files)
{
    MI_U32 u32i;

    for (u32i = 0; u32i < MI_AI_MAX_CHN_NUM; u32i++)
    {
        if (!IS_ERR_OR_NULL(files[u32i]))
        {
            filp_close(files[u32i], NULL);
        }
        files[u32i] = NULL;
    }
}

static MI_S32 _MI_AI_ProcDumpPcm(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret                  = MI_SUCCESS;
    _MI_AI_DevInfo_t *pstAiDevInfo = (_MI_AI_DevInfo_t *)pUsrData;
    MI_AUDIO_DEV AiDevId           = pstAiDevInfo->AiDevId;
    MI_U8 au8FileName[256]         = {0};
    MI_U32 u32OutSampleRate        = pstAiDevInfo->stDevAttr.eSamplerate;
    MI_U32 u32i;
    MI_U8 au8ModeName[10];

    MI_SYS_BUG_ON(1189, handle.OnPrintOut == NULL);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        handle.OnPrintOut(handle, "MI_AI Dev%d is disable. \n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (3 != argc)
    {
        handle.OnPrintOut(handle, "Illegal command format.\n");
        handle.OnPrintOut(handle, "dump [Path] [ON/on/1, OFF/off/0].\n");
        return MI_AI_ERR_NOT_SUPPORT;
    }

    if (strlen(argv[1]) > sizeof(au8FileName) - MI_AI_DUMP_NAME_SIZE)
    {
        handle.OnPrintOut(handle, "Path is too long.\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }

    mutex_lock(&ai_dump_lock);
    if ((0 == strcmp(argv[2], "ON")) || (0 == strcmp(argv[2], "on")) || (0 == strcmp(argv[2], "1")))
    {
        if (TRUE == _gastAiDumpInfo[AiDevId].bDumpEnable)
        {
            handle.OnPrintOut(handle, "MI_AI Dev%d is dumping. \n", AiDevId);
        }
        else
        {
            for (u32i = 0; u32i < MI_AI_MAX_CHN_NUM; u32i++)
            {
                if (((pstAiDevInfo->astChanInfo[u32i].bChanEnable)
                     && ((E_MI_AUDIO_SOUND_MODE_MONO == pstAiDevInfo->stDevAttr.eSoundmode)
                         || (E_MI_AUDIO_SOUND_MODE_STEREO == pstAiDevInfo->stDevAttr.eSoundmode)))
                    || ((E_MI_AUDIO_SOUND_MODE_QUEUE == pstAiDevInfo->stDevAttr.eSoundmode) && (pstAiDevInfo->astChanInfo[0].bChanEnable)
                        && (u32i < pstAiDevInfo->stDevAttr.u32ChnCnt)))
                {
                    memset(au8ModeName, 0, sizeof(au8ModeName));
                    if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAiDevInfo->stDevAttr.eSoundmode)
                        || (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAiDevInfo->stDevAttr.eSoundmode))
                    {
                        strcpy(au8ModeName, "Mono");
                    }
                    else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAiDevInfo->stDevAttr.eSoundmode)
                    {
                        strcpy(au8ModeName, "Stereo");
                    }

                    if ('/' == argv[1][strlen(argv[1]) - 1])
                    {
                        sprintf(au8FileName, "%sDev%d_Chn%d_%s_%d.pcm", argv[1], AiDevId, u32i, au8ModeName, u32OutSampleRate);
                    }
                    else
                    {
                        sprintf(au8FileName, "%s/Dev%d_Chn%d_%s_%d.pcm", argv[1], AiDevId, u32i, au8ModeName, u32OutSampleRate);
                    }

                    handle.OnPrintOut(handle, "File:%s\n", au8FileName);
                    _gastAiDumpInfo[AiDevId].astFile[u32i] = filp_open(au8FileName, O_RDWR | O_CREAT, 0644);
                    if (IS_ERR(_gastAiDumpInfo[AiDevId].astFile[u32i]))
                    {
                        handle.OnPrintOut(handle, "Open Failed:%s\n", au8FileName);
                        _MI_AI_CloseDumpFiles(_gastAiDumpInfo[AiDevId].astFile);
                        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                        goto OUT;
                    }
                }
            }
            _gastAiDumpInfo[AiDevId].bDumpEnable = TRUE;
        }
    }
    else if ((0 == strcmp(argv[2], "OFF")) || (0 == strcmp(argv[2], "off")) || (0 == strcmp(argv[2], "0")))
    {
        if (FALSE == _gastAiDumpInfo[AiDevId].bDumpEnable)
        {
            handle.OnPrintOut(handle, "MI_AI Dev%d is not dumping. \n", AiDevId);
        }
        else
        {
            _MI_AI_CloseDumpFiles(_gastAiDumpInfo[AiDevId].astFile);
            _gastAiDumpInfo[AiDevId].u32Count     = 0;
            _gastAiDumpInfo[AiDevId].u32TotalSize = 0;
            _gastAiDumpInfo[AiDevId].bDumpEnable  = FALSE;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "dump [Path] [ON/OFF] ; Dump pcm data .\n");
        s32Ret = MI_AI_ERR_NOT_SUPPORT;
    }

OUT:
    mutex_unlock(&ai_dump_lock);
    return s32Ret;
}

static MI_S32 _MI_AI_ProcDumpMhalChn(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret                  = MI_SUCCESS;
    _MI_AI_DevInfo_t *pstAiDevInfo = (_MI_AI_DevInfo_t *)pUsrData;
    MI_AUDIO_DEV AiDevId           = pstAiDevInfo->AiDevId;
    MI_U8 au8FileName[256]         = {0};
    MI_U32 u32OutSampleRate        = pstAiDevInfo->stDevAttr.eSamplerate;
    MI_U32 u32ChnIdx;
    MI_U32 u32MhalChnCnt = 0;

    MI_SYS_BUG_ON(1319, handle.OnPrintOut == NULL);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        handle.OnPrintOut(handle, "MI_AI Dev%d is disable. \n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (3 != argc)
    {
        handle.OnPrintOut(handle, "Illegal command format.\n");
        handle.OnPrintOut(handle, "dump_mhal_chn [Path] [ON/on/1, OFF/off/0].\n");
        return MI_AI_ERR_NOT_SUPPORT;
    }

    if (strlen(argv[1]) > sizeof(au8FileName) - MI_AI_DUMP_NAME_SIZE)
    {
        handle.OnPrintOut(handle, "Path is too long.\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }

    mutex_lock(&ai_dump_lock);
    if ((0 == strcmp(argv[2], "ON")) || (0 == strcmp(argv[2], "on")) || (0 == strcmp(argv[2], "1")))
    {
        if (TRUE == _gastAiDumpMhalChnInfo[AiDevId].bDumpMhalChnEnable)
        {
            handle.OnPrintOut(handle, "MI_AI Dev%d is dumping. \n", AiDevId);
        }
        else
        {
            if ((0 == AiDevId) || (3 == AiDevId))
            {
                if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAiDevInfo->stDevAttr.eSoundmode)
                    || (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAiDevInfo->stDevAttr.eSoundmode))
                {
                    if (1 == pstAiDevInfo->stDevAttr.u32ChnCnt)
                    {
                        u32MhalChnCnt = 2;
                    }
                    else if (2 == pstAiDevInfo->stDevAttr.u32ChnCnt)
                    {
                        u32MhalChnCnt = 4;
                    }
                }
                else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAiDevInfo->stDevAttr.eSoundmode)
                {
                    if (1 == pstAiDevInfo->stDevAttr.u32ChnCnt)
                    {
                        u32MhalChnCnt = 4;
                    }
                }
            }
            else if (1 == AiDevId)
            {
                if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAiDevInfo->stDevAttr.eSoundmode)
                    || (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAiDevInfo->stDevAttr.eSoundmode))
                {
                    if (1 == pstAiDevInfo->stDevAttr.u32ChnCnt)
                    {
                        u32MhalChnCnt = 2;
                    }
                    else if (2 == pstAiDevInfo->stDevAttr.u32ChnCnt)
                    {
                        u32MhalChnCnt = 4;
                    }
                    else if (4 == pstAiDevInfo->stDevAttr.u32ChnCnt)
                    {
                        u32MhalChnCnt = 8;
                    }
                }
                else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAiDevInfo->stDevAttr.eSoundmode)
                {
                    if (1 == pstAiDevInfo->stDevAttr.u32ChnCnt)
                    {
                        u32MhalChnCnt = 4;
                    }
                    else if (2 == pstAiDevInfo->stDevAttr.u32ChnCnt)
                    {
                        u32MhalChnCnt = 8;
                    }
                }
            }
            else if (2 == AiDevId)
            {
                if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAiDevInfo->stDevAttr.eSoundmode)
                    || (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAiDevInfo->stDevAttr.eSoundmode))
                {
                    if (2 == pstAiDevInfo->stDevAttr.u32ChnCnt)
                    {
                        u32MhalChnCnt = 2;
                    }
                }
                else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAiDevInfo->stDevAttr.eSoundmode)
                {
                    if (1 == pstAiDevInfo->stDevAttr.u32ChnCnt)
                    {
                        u32MhalChnCnt = 2;
                    }
                }
            }
            else if ((4 == AiDevId) || (5 == AiDevId))
            {
                if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAiDevInfo->stDevAttr.eSoundmode)
                    || (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAiDevInfo->stDevAttr.eSoundmode))
                {
                    if (4 == pstAiDevInfo->stDevAttr.u32ChnCnt)
                    {
                        u32MhalChnCnt = 8;
                    }
                }
                else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAiDevInfo->stDevAttr.eSoundmode)
                {
                    if (2 == pstAiDevInfo->stDevAttr.u32ChnCnt)
                    {
                        u32MhalChnCnt = 8;
                    }
                }
            }

            _gastAiDumpMhalChnInfo[AiDevId].u32ChnCnt = u32MhalChnCnt;
            for (u32ChnIdx = 0; u32ChnIdx < u32MhalChnCnt; u32ChnIdx++)
            {
                if ('/' == argv[1][strlen(argv[1]) - 1])
                {
                    sprintf(au8FileName, "%sDev%d_Chn%d_%d.pcm", argv[1], AiDevId, u32ChnIdx, u32OutSampleRate);
                }
                else
                {
                    sprintf(au8FileName, "%s/Dev%d_Chn%d_%d.pcm", argv[1], AiDevId, u32ChnIdx, u32OutSampleRate);
                }

                handle.OnPrintOut(handle, "File:%s\n", au8FileName);
                _gastAiDumpMhalChnInfo[AiDevId].astFile[u32ChnIdx] = filp_open(au8FileName, O_RDWR | O_CREAT, 0644);
                if (IS_ERR(_gastAiDumpMhalChnInfo[AiDevId].astFile[u32ChnIdx]))
                {
                    handle.OnPrintOut(handle, "Open Failed:%s\n", au8FileName);
                    _MI_AI_CloseDumpFiles(_gastAiDumpMhalChnInfo[AiDevId].astFile);
                    s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
                    goto OUT;
                }
            }
            _gastAiDumpMhalChnInfo[AiDevId].bDumpMhalChnEnable = TRUE;
        }
    }
    else if ((0 == strcmp(argv[2], "OFF")) || (0 == strcmp(argv[2], "off")) || (0 == strcmp(argv[2], "0")))
    {
        if (FALSE == _gastAiDumpMhalChnInfo[AiDevId].bDumpMhalChnEnable)
        {
            handle.OnPrintOut(handle, "MI_AI Dev%d is not dumping. \n", AiDevId);
        }
        else
        {
            _MI_AI_CloseDumpFiles(_gastAiDumpMhalChnInfo[AiDevId].astFile);
            _gastAiDumpMhalChnInfo[AiDevId].bDumpMhalChnEnable = FALSE;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "dump_mhal_chn [Path] [ON/OFF] ; Dump pcm data .\n");
        s32Ret = MI_AI_ERR_NOT_SUPPORT;
    }

OUT:
    mutex_unlock(&ai_dump_lock);
    return s32Ret;
}

static MI_S32 _MI_AI_DumpPcm(_MI_AI_DumpPcmInfo_t *pstDumpInfo, MI_AI_CHN AiChn, MI_S8 *ps8Buff, MI_U32 u32Len)
{
    mm_segment_t old_fs;
    struct file *pstWriteFile;

    mutex_lock(&ai_dump_lock);
    pstWriteFile = pstDumpInfo->astFile[AiChn];
    /* No file: the dump has just ended, or it is older than the channel. */
    if (NULL != pstWriteFile)
    {
        old_fs = get_fs();
        set_fs(KERNEL_DS);
        vfs_write(pstWriteFile, ps8Buff, u32Len, &pstWriteFile->f_pos);
        set_fs(old_fs);
    }
    mutex_unlock(&ai_dump_lock);
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_DumpAllChnData(_MI_AI_DumpMhalChnInfo_t *pstDumpMhalChnInfo, MI_S16 *ps16Buf, MI_U32 u32Len)
{
    MI_U32 u32i, u32ChnIdx;
    MI_S16 *ps16Sample = ps16Buf;
    mm_segment_t old_fs;

    MI_SYS_BUG_ON(1519, NULL == pstDumpMhalChnInfo);
    MI_SYS_BUG_ON(1520, NULL == ps16Buf);

    mutex_lock(&ai_dump_lock);
    if ((FALSE == pstDumpMhalChnInfo->bDumpMhalChnEnable) || (0 == pstDumpMhalChnInfo->u32ChnCnt))
    {
        mutex_unlock(&ai_dump_lock);
        return MI_SUCCESS;
    }

    old_fs = get_fs();
    set_fs(KERNEL_DS);
    for (u32i = 0; u32i < u32Len / pstDumpMhalChnInfo->u32ChnCnt / sizeof(MI_S16); u32i++)
    {
        for (u32ChnIdx = 0; u32ChnIdx < pstDumpMhalChnInfo->u32ChnCnt; u32ChnIdx++)
        {
            vfs_write(pstDumpMhalChnInfo->astFile[u32ChnIdx], (const char *)ps16Sample, sizeof(MI_S16),
                      &pstDumpMhalChnInfo->astFile[u32ChnIdx]->f_pos);
            ps16Sample++;
        }
    }
    set_fs(old_fs);
    mutex_unlock(&ai_dump_lock);

    return MI_SUCCESS;
}

static void mi_ai_timer_func(unsigned long data)
{
    _MI_AI_Timer_t *pstAiTimer = (_MI_AI_Timer_t *)data;
    _MI_AI_Timer_t (*pstAiTimerArray)[MI_AI_TIMER_NUM];
    _MI_AI_DevInfo_t *pstDevInfo;
    MI_U64 u64CurTimeStamp;
    MI_U32 u32TmpMsecs;

    mi_sys_GetCurPts(&u64CurTimeStamp);
    BUG_ON(!pstAiTimer);

    spin_lock(&ai_timer_lock);
    if (!ai_timer_run[(data - (unsigned long)_gastAiDevInfo) / sizeof(_gastAiDevInfo[0])])
    {
        spin_unlock(&ai_timer_lock);
        return;
    }

    pstAiTimerArray = (void *)(pstAiTimer - pstAiTimer->u32TimerId);
    BUG_ON(!pstAiTimerArray);
    pstDevInfo = container_of((_MI_AI_Timer_t(*)[3])pstAiTimerArray, _MI_AI_DevInfo_t, ai_fake_isr);
    BUG_ON(!pstDevInfo);

    if (pstDevInfo->bDevAttrSet && pstDevInfo->bDevEnable)
    {
        if (pstDevInfo->totalTriggerTime == pstAiTimer->triggerCount)
        {
            pstDevInfo->totalTriggerTime++;
            mi_sys_NotifyWakeupISREvent(pstDevInfo->hDevSysHandle, 0);
            pstDevInfo->u64TriggerPts = u64CurTimeStamp;
        }

        u32TmpMsecs = (pstDevInfo->u64WakeUpNsecs / 1000 - u64CurTimeStamp + pstDevInfo->u64TriggerPts) / 1000;
        CamOsTimerModify(&pstAiTimer->stAiTimer, u32TmpMsecs);
        pstAiTimer->triggerCount = pstDevInfo->totalTriggerTime;
    }
    else
    {
        u32TmpMsecs = pstDevInfo->u64WakeUpNsecs / 1000000;
        CamOsTimerModify(&pstAiTimer->stAiTimer, u32TmpMsecs);
    }
    spin_unlock(&ai_timer_lock);
}

static MI_S32 _MI_AI_DeinterleaveData(MI_SYS_BufInfo_t *pstOutputBufInfo, _MI_AI_DevInfo_t *pstAiDevInfo, MI_S32 s32ChnIdx)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S16 *ps16DestAddr;
    MI_S16 *ps16SrcAddr = NULL;
    MI_U32 u32BufSize;
    MI_BOOL bInterleaved;
    MI_U32 u32BufLenSmp;
    MI_U32 u32idx;
    MI_U32 u32ChnCnt;
    MI_U32 u32ChnIdx;
    MI_U32 u32AiChnCnt  = 0;
    MI_U32 u32SrcChnCnt = 0;
    MI_U32 u32SrcChnIdx;
    MI_U32 u32BitWidthByte;
    MI_U32 u32TmpChnIdx;
    MI_U32 u32CopySize;
    MI_AUDIO_DEV AinDevId   = pstAiDevInfo->AiDevId;
    MI_U32 u32DmaCopyOffset = 0;
    MI_U32 u32SrcDmaOffset  = 0;
    MI_U32 u32ChnDataSize;
    MI_U32 u32ExtAecSndChn = 0;
    MI_U32 u32CopyTimes;
    MI_U32 u32TmpDmaCopyOffset = 0;

    MI_AI_CHECK_POINTER(1665, pstOutputBufInfo);
    MI_AI_CHECK_POINTER(1666, pstAiDevInfo);
    MI_AI_CHECK_CHNID(1667, AinDevId, s32ChnIdx);

    if (E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfo[pstAiDevInfo->AiDevId].stDevAttr.eSoundmode)
    {
        if (_gastAiDevInfo[AinDevId].astChanInfo[s32ChnIdx].stAiExtAecAttr.bEnableExtAec)
        {
            u32ExtAecSndChn = _gastAiDevInfo[AinDevId].astChanInfo[s32ChnIdx].stAiExtAecAttr.AiAecSndChn;
            MI_SYS_BUG_ON(1682, u32ExtAecSndChn >= _gastAiDevInfo[AinDevId].stDevAttr.u32ChnCnt);
        }
    }

    bInterleaved = pstAiDevInfo->bInterleaved;
    u32ChnCnt    = pstAiDevInfo->stDevAttr.u32ChnCnt;
    MI_AI_TRANS_BITWIDTH_TO_BYTE(1689, pstAiDevInfo->stDevAttr.eBitwidth, u32BitWidthByte);
    u32BufSize   = pstOutputBufInfo->stRawData.u32BufSize;
    u32BufLenSmp = u32BufSize / u32BitWidthByte;

    if (E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfo[AinDevId].stDevAttr.eSoundmode)
    {
        u32AiChnCnt = 1;
        if (2 != AinDevId)
        {
            u32SrcChnCnt = 1;
        }
        else
        {
            u32SrcChnCnt = 0;
        }
    }
    else if (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfo[AinDevId].stDevAttr.eSoundmode)
    {
        u32AiChnCnt = 2;
        if (2 != AinDevId)
        {
            u32SrcChnCnt = 2;
        }
        else
        {
            u32SrcChnCnt = 0;
        }
    }
    else if (E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfo[AinDevId].stDevAttr.eSoundmode)
    {
        u32AiChnCnt = _gastAiDevInfo[AinDevId].stDevAttr.u32ChnCnt;
        if (2 != AinDevId)
        {
            if (1 == u32AiChnCnt)
            {
                u32SrcChnCnt = 1;
            }
            else
            {
                u32SrcChnCnt = 2;
            }
        }
        else
        {
            u32SrcChnCnt = 0;
        }
    }

    u32BufLenSmp = u32BufLenSmp / (u32AiChnCnt + u32SrcChnCnt);
    u32CopySize  = u32BufSize / (u32AiChnCnt + u32SrcChnCnt);

    if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAiDevInfo->stDevAttr.eSoundmode)
    {
        u32ChnCnt *= 2;
    }

    if ((0 == AinDevId) || (1 == AinDevId) || (3 == AinDevId))
    {
        u32ChnCnt *= 2;
        if (8 == u32ChnCnt)
        {
            u32DmaCopyOffset = 4;
        }
        else
        {
            u32DmaCopyOffset = 0;
        }

        switch (u32ChnCnt)
        {
            case 2:
                u32SrcDmaOffset = 1;
                break;
            case 4:
            case 8:
                u32SrcDmaOffset = 2;
                break;
            default:
                DBG_ERR(1790, "MI AI channel count is illegal, count:%d.\n", u32ChnCnt / 2);
                break;
        }
    }
    else if (2 == AinDevId)
    {
        u32DmaCopyOffset = 0;
        u32SrcDmaOffset  = 0;
    }
    else if ((4 == AinDevId) || (5 == AinDevId))
    {
        u32ChnCnt       = 8;
        u32SrcDmaOffset = 2;
        if (E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfo[AinDevId].stDevAttr.eSoundmode)
        {
            switch (s32ChnIdx)
            {
                case 0:
                    u32DmaCopyOffset = 0;
                    break;
                case 1:
                    u32DmaCopyOffset = 1;
                    break;
                case 2:
                    u32DmaCopyOffset = 4;
                    break;
                case 3:
                    u32DmaCopyOffset = 5;
                    break;
                default:
                    DBG_ERR(1827, "MI AI channel count is illegal, count:%d.\n", s32ChnIdx);
                    break;
            }
        }
        else if (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfo[AinDevId].stDevAttr.eSoundmode)
        {
            switch (s32ChnIdx)
            {
                case 0:
                    u32DmaCopyOffset = 0;
                    break;
                case 1:
                    u32DmaCopyOffset = 4;
                    break;
                default:
                    DBG_ERR(1843, "MI AI channel count is illegal, count:%d.\n", s32ChnIdx);
                    break;
            }
        }
    }

    if (FALSE == bInterleaved)
    {
        if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAiDevInfo->stDevAttr.eSoundmode)
            || (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAiDevInfo->stDevAttr.eSoundmode))
        {
            u32ChnDataSize = u32AiChnCnt * u32CopySize;
            if ((0 == AinDevId) || (1 == AinDevId) || (2 == AinDevId) || (3 == AinDevId))
            {
                ps16DestAddr = (MI_S16 *)pstOutputBufInfo->stRawData.pVirAddr;
                MI_AI_DEST_BUG_ON(1862, ps16DestAddr);
                ps16SrcAddr = (MI_S16 *)(pstAiDevInfo->pu8TempBufAddr + (u32DmaCopyOffset + s32ChnIdx) * u32CopySize);
                MI_AI_SRC_BUG_ON(1865, ps16SrcAddr);
                memcpy(ps16DestAddr, ps16SrcAddr, u32ChnDataSize);
            }
            else if ((4 == AinDevId) || (5 == AinDevId))
            {
                if (E_MI_AUDIO_SOUND_MODE_MONO == pstAiDevInfo->stDevAttr.eSoundmode)
                {
                    ps16DestAddr = (MI_S16 *)pstOutputBufInfo->stRawData.pVirAddr;
                    MI_AI_DEST_BUG_ON(1875, ps16DestAddr);
                    ps16SrcAddr = (MI_S16 *)(pstAiDevInfo->pu8TempBufAddr + u32DmaCopyOffset * u32CopySize);
                    MI_AI_SRC_BUG_ON(1878, ps16SrcAddr);
                    memcpy(ps16DestAddr, ps16SrcAddr, u32ChnDataSize);
                }
                else
                {
                    for (u32ChnIdx = 0; u32ChnIdx < u32ChnCnt; u32ChnIdx++)
                    {
                        switch (u32ChnIdx)
                        {
                            case 0:
                                u32DmaCopyOffset = 0;
                                break;
                            case 1:
                                u32DmaCopyOffset = 1;
                                break;
                            case 2:
                                u32DmaCopyOffset = 4;
                                break;
                            case 3:
                                u32DmaCopyOffset = 5;
                                break;
                        }

                        ps16DestAddr = (MI_S16 *)(pstOutputBufInfo->stRawData.pVirAddr + u32ChnIdx * u32CopySize);
                        MI_AI_DEST_BUG_ON(1906, ps16DestAddr);
                        ps16SrcAddr = (MI_S16 *)(pstAiDevInfo->pu8TempBufAddr + u32DmaCopyOffset * u32CopySize);
                        MI_AI_SRC_BUG_ON(1909, ps16SrcAddr);
                        memcpy(ps16DestAddr, ps16SrcAddr, u32CopySize);
                    }
                }
            }

            if (2 != AinDevId)
            {
                ps16DestAddr = (MI_S16 *)(pstOutputBufInfo->stRawData.pVirAddr + u32ChnDataSize);
                MI_AI_DEST_BUG_ON(1919, ps16DestAddr);
                if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAiDevInfo->stDevAttr.eSoundmode)
                    && (_gastAiDevInfo[AinDevId].astChanInfo[s32ChnIdx].stAiExtAecAttr.bEnableExtAec))
                {
                    ps16SrcAddr = NULL;
                    if ((0 == AinDevId) || (1 == AinDevId) || (3 == AinDevId))
                    {
                        ps16SrcAddr = (MI_S16 *)(pstAiDevInfo->pu8TempBufAddr + (u32DmaCopyOffset + u32ExtAecSndChn) * u32CopySize);
                        MI_AI_SRC_BUG_ON(1929, ps16SrcAddr);
                    }
                    else if ((4 == AinDevId) || (5 == AinDevId))
                    {
                        switch (u32ExtAecSndChn)
                        {
                            case 0:
                                u32TmpDmaCopyOffset = 0;
                                break;
                            case 1:
                                u32TmpDmaCopyOffset = 1;
                                break;
                            case 2:
                                u32TmpDmaCopyOffset = 4;
                                break;
                            case 3:
                                u32TmpDmaCopyOffset = 5;
                                break;
                        }

                        ps16SrcAddr = (MI_S16 *)(pstAiDevInfo->pu8TempBufAddr + u32TmpDmaCopyOffset * u32CopySize);
                        MI_AI_SRC_BUG_ON(1954, ps16SrcAddr);
                    }
                }
                else
                {
                    ps16SrcAddr = (MI_S16 *)(pstAiDevInfo->pu8TempBufAddr + u32SrcDmaOffset * u32CopySize);
                    MI_AI_SRC_BUG_ON(1966, ps16SrcAddr);
                }
                memcpy(ps16DestAddr, ps16SrcAddr, u32SrcChnCnt * u32CopySize);
            }
        }
        else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAiDevInfo->stDevAttr.eSoundmode)
        {
            u32CopyTimes = u32CopySize / u32BitWidthByte;
            ps16DestAddr = (MI_S16 *)pstOutputBufInfo->stRawData.pVirAddr;
            MI_AI_DEST_BUG_ON(1976, ps16DestAddr);
            ps16SrcAddr = (MI_S16 *)pstAiDevInfo->pu8TempBufAddr;
            MI_AI_SRC_BUG_ON(1979, ps16SrcAddr);
            for (u32idx = 0; u32idx < u32CopyTimes; u32idx++)
            {
                if ((0 == AinDevId) || (1 == AinDevId) || (2 == AinDevId) || (3 == AinDevId))
                {
                    MI_AI_DEST_BUG_ON(1991, &ps16DestAddr[u32idx * 2]);
                    MI_AI_DEST_BUG_ON(1995, &ps16DestAddr[u32idx * 2 + 1]);
                    MI_AI_SRC_BUG_ON(1999, &ps16SrcAddr[u32idx + (((u32DmaCopyOffset + s32ChnIdx * 2) * u32CopySize) / sizeof(MI_S16))]);
                    MI_AI_SRC_BUG_ON(2002, &ps16SrcAddr[u32idx + (((u32DmaCopyOffset + s32ChnIdx * 2 + 1) * u32CopySize) / sizeof(MI_S16))]);
                    ps16DestAddr[u32idx * 2]     = ps16SrcAddr[u32idx + (((u32DmaCopyOffset + s32ChnIdx * 2) * u32CopySize) / sizeof(MI_S16))];
                    ps16DestAddr[u32idx * 2 + 1] = ps16SrcAddr[u32idx + (((u32DmaCopyOffset + s32ChnIdx * 2 + 1) * u32CopySize) / sizeof(MI_S16))];
                }
                else if ((4 == AinDevId) || (5 == AinDevId))
                {
                    MI_AI_DEST_BUG_ON(2013, &ps16DestAddr[u32idx * 2]);
                    MI_AI_DEST_BUG_ON(2017, &ps16DestAddr[u32idx * 2 + 1]);
                    MI_AI_SRC_BUG_ON(2020, &ps16SrcAddr[u32idx + (((u32DmaCopyOffset) * u32CopySize) / sizeof(MI_S16))]);
                    MI_AI_SRC_BUG_ON(2022, &ps16SrcAddr[u32idx + (((u32DmaCopyOffset + 1) * u32CopySize) / sizeof(MI_S16))]);
                    ps16DestAddr[u32idx * 2]     = ps16SrcAddr[u32idx + (((u32DmaCopyOffset) * u32CopySize) / sizeof(MI_S16))];
                    ps16DestAddr[u32idx * 2 + 1] = ps16SrcAddr[u32idx + (((u32DmaCopyOffset + 1) * u32CopySize) / sizeof(MI_S16))];
                }

                if (2 != AinDevId)
                {
                    MI_AI_DEST_BUG_ON(2033, &ps16DestAddr[u32idx * 2 + u32CopySize]);
                    MI_AI_DEST_BUG_ON(2036, &ps16DestAddr[u32idx * 2 + 1 + u32CopySize]);
                    ps16DestAddr[u32idx * 2 + u32CopySize] = ps16SrcAddr[u32idx + ((u32SrcDmaOffset * u32CopySize) / sizeof(MI_S16))];
                    MI_AI_SRC_BUG_ON(2043, &ps16SrcAddr[u32idx + ((u32SrcDmaOffset * u32CopySize) / sizeof(MI_S16))]);
                    MI_AI_SRC_BUG_ON(2046, &ps16SrcAddr[u32idx + (((u32SrcDmaOffset + 1) * u32CopySize) / sizeof(MI_S16))]);
                    ps16DestAddr[u32idx * 2 + 1 + u32CopySize] = ps16SrcAddr[u32idx + (((u32SrcDmaOffset + 1) * u32CopySize) / sizeof(MI_S16))];
                }
            }
        }
    }
    else
    {
        ps16DestAddr = (MI_S16 *)pstOutputBufInfo->stRawData.pVirAddr;
        MI_AI_DEST_BUG_ON(2058, ps16DestAddr);
        ps16SrcAddr = (MI_S16 *)pstAiDevInfo->pu8TempBufAddr;
        MI_AI_SRC_BUG_ON(2063, ps16SrcAddr);
        u32ChnDataSize = u32CopySize;

        for (u32idx = 0; u32idx < u32BufLenSmp; u32idx++)
        {
            if (E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfo[AinDevId].stDevAttr.eSoundmode)
            {
                if ((0 == AinDevId) || (1 == AinDevId) || (2 == AinDevId) || (3 == AinDevId))
                {
                    MI_AI_DEST_BUG_ON(2077, &ps16DestAddr[u32idx]);
                    MI_AI_SRC_BUG_ON(2080, &ps16SrcAddr[(u32DmaCopyOffset + s32ChnIdx) + u32idx * u32ChnCnt]);
                    ps16DestAddr[u32idx] = ps16SrcAddr[(u32DmaCopyOffset + s32ChnIdx) + u32idx * u32ChnCnt];
                }
                else if ((4 == AinDevId) || (5 == AinDevId))
                {
                    MI_AI_DEST_BUG_ON(2090, &ps16DestAddr[u32idx]);
                    MI_AI_SRC_BUG_ON(2093, &ps16SrcAddr[(u32DmaCopyOffset) + u32idx * u32ChnCnt]);
                    ps16DestAddr[u32idx] = ps16SrcAddr[(u32DmaCopyOffset) + u32idx * u32ChnCnt];
                }

                if (2 != AinDevId)
                {
                    if (_gastAiDevInfo[AinDevId].astChanInfo[s32ChnIdx].stAiExtAecAttr.bEnableExtAec)
                    {
                        if ((0 == AinDevId) || (1 == AinDevId) || (3 == AinDevId))
                        {
                            MI_AI_DEST_BUG_ON(2108, &ps16DestAddr[u32idx + u32ChnDataSize / sizeof(MI_S16)]);
                            MI_AI_SRC_BUG_ON(2111, &ps16SrcAddr[(u32DmaCopyOffset + u32ExtAecSndChn) + u32idx * u32ChnCnt]);
                            ps16DestAddr[u32idx + u32ChnDataSize / sizeof(MI_S16)] = ps16SrcAddr[(u32DmaCopyOffset + u32ExtAecSndChn) + u32idx * u32ChnCnt];
                        }
                        else if ((4 == AinDevId) || (5 == AinDevId))
                        {
                            switch (u32ExtAecSndChn)
                            {
                                case 0:
                                    u32TmpDmaCopyOffset = 0;
                                    break;
                                case 1:
                                    u32TmpDmaCopyOffset = 1;
                                    break;
                                case 2:
                                    u32TmpDmaCopyOffset = 4;
                                    break;
                                case 3:
                                    u32TmpDmaCopyOffset = 5;
                                    break;
                            }

                            MI_AI_DEST_BUG_ON(2141, &ps16DestAddr[u32idx + u32ChnDataSize / sizeof(MI_S16)]);
                            MI_AI_SRC_BUG_ON(2144, &ps16SrcAddr[(u32TmpDmaCopyOffset) + u32idx * u32ChnCnt]);
                            ps16DestAddr[u32idx + u32ChnDataSize / sizeof(MI_S16)] = ps16SrcAddr[(u32TmpDmaCopyOffset) + u32idx * u32ChnCnt];
                        }
                    }
                    else
                    {
                        MI_AI_DEST_BUG_ON(2155, &ps16DestAddr[u32idx + (u32ChnDataSize / sizeof(MI_S16))]);
                        MI_AI_SRC_BUG_ON(2158, &ps16SrcAddr[u32SrcDmaOffset + (s32ChnIdx % u32SrcChnCnt) + u32idx * u32ChnCnt]);
                        ps16DestAddr[u32idx + (u32ChnDataSize / sizeof(MI_S16))] = ps16SrcAddr[u32SrcDmaOffset + (s32ChnIdx % u32SrcChnCnt) + u32idx * u32ChnCnt];
                    }
                }
            }
            else if (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfo[AinDevId].stDevAttr.eSoundmode)
            {
                if ((0 == AinDevId) || (1 == AinDevId) || (2 == AinDevId) || (3 == AinDevId))
                {
                    MI_AI_DEST_BUG_ON(2174, &ps16DestAddr[u32idx * 2]);
                    MI_AI_SRC_BUG_ON(2177, &ps16SrcAddr[(u32DmaCopyOffset + s32ChnIdx * 2) + u32idx * u32ChnCnt]);
                    ps16DestAddr[u32idx * 2] = ps16SrcAddr[(u32DmaCopyOffset + s32ChnIdx * 2) + u32idx * u32ChnCnt];
                    MI_AI_DEST_BUG_ON(2183, &ps16DestAddr[u32idx * 2 + 1]);
                    MI_AI_SRC_BUG_ON(2186, &ps16SrcAddr[(u32DmaCopyOffset + s32ChnIdx * 2 + 1) + u32idx * u32ChnCnt]);
                    ps16DestAddr[u32idx * 2 + 1] = ps16SrcAddr[(u32DmaCopyOffset + s32ChnIdx * 2 + 1) + u32idx * u32ChnCnt];
                }
                else if ((4 == AinDevId) || (5 == AinDevId))
                {
                    MI_AI_DEST_BUG_ON(2195, &ps16DestAddr[u32idx * 2]);
                    MI_AI_SRC_BUG_ON(2198, &ps16SrcAddr[(u32DmaCopyOffset) + u32idx * u32ChnCnt]);
                    ps16DestAddr[u32idx * 2] = ps16SrcAddr[(u32DmaCopyOffset) + u32idx * u32ChnCnt];
                    MI_AI_DEST_BUG_ON(2203, &ps16DestAddr[u32idx * 2 + 1]);
                    MI_AI_SRC_BUG_ON(2206, &ps16SrcAddr[(u32DmaCopyOffset + 1) + u32idx * u32ChnCnt]);
                    ps16DestAddr[u32idx * 2 + 1] = ps16SrcAddr[(u32DmaCopyOffset + 1) + u32idx * u32ChnCnt];
                }

                if (2 != AinDevId)
                {
                    MI_AI_DEST_BUG_ON(2214, &ps16DestAddr[u32idx * 2 + u32CopySize]);
                    MI_AI_SRC_BUG_ON(2217, &ps16SrcAddr[u32SrcDmaOffset + u32idx * u32ChnCnt]);
                    ps16DestAddr[u32idx * 2 + u32CopySize] = ps16SrcAddr[u32SrcDmaOffset + u32idx * u32ChnCnt];
                    MI_AI_DEST_BUG_ON(2223, &ps16DestAddr[u32idx * 2 + 1 + u32CopySize]);
                    MI_AI_SRC_BUG_ON(2226, &ps16SrcAddr[u32SrcDmaOffset + 1 + u32idx * u32ChnCnt]);
                    ps16DestAddr[u32idx * 2 + 1 + u32CopySize] = ps16SrcAddr[u32SrcDmaOffset + 1 + u32idx * u32ChnCnt];
                }
            }
            else if (E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfo[AinDevId].stDevAttr.eSoundmode)
            {
                for (u32TmpChnIdx = 0; u32TmpChnIdx < _gastAiDevInfo[AinDevId].stDevAttr.u32ChnCnt; u32TmpChnIdx++)
                {
                    if ((0 == AinDevId) || (1 == AinDevId) || (2 == AinDevId) || (3 == AinDevId))
                    {
                        MI_AI_DEST_BUG_ON(2244, &ps16DestAddr[u32TmpChnIdx * (u32CopySize / sizeof(MI_S16)) + u32idx]);
                        MI_AI_SRC_BUG_ON(2247, &ps16SrcAddr[(u32DmaCopyOffset + u32TmpChnIdx) + u32idx * u32ChnCnt]);
                        ps16DestAddr[u32TmpChnIdx * (u32CopySize / sizeof(MI_S16)) + u32idx] = ps16SrcAddr[(u32DmaCopyOffset + u32TmpChnIdx) + u32idx * u32ChnCnt];
                    }
                    else if ((4 == AinDevId) || (5 == AinDevId))
                    {
                        switch (u32TmpChnIdx)
                        {
                            case 0:
                                u32TmpDmaCopyOffset = 0;
                                break;
                            case 1:
                                u32TmpDmaCopyOffset = 1;
                                break;
                            case 2:
                                u32TmpDmaCopyOffset = 4;
                                break;
                            case 3:
                                u32TmpDmaCopyOffset = 5;
                                break;
                        }

                        MI_AI_DEST_BUG_ON(2276, &ps16DestAddr[u32TmpChnIdx * (u32CopySize / sizeof(MI_S16)) + u32idx]);
                        MI_AI_SRC_BUG_ON(2279, &ps16SrcAddr[(u32TmpDmaCopyOffset) + u32idx * u32ChnCnt]);
                        ps16DestAddr[u32TmpChnIdx * (u32CopySize / sizeof(MI_S16)) + u32idx] = ps16SrcAddr[(u32TmpDmaCopyOffset) + u32idx * u32ChnCnt];
                    }
                }

                if (2 != AinDevId)
                {
                    for (u32SrcChnIdx = 0; u32SrcChnIdx < u32SrcChnCnt; u32SrcChnIdx++)
                    {
                        MI_AI_DEST_BUG_ON(2303, &ps16DestAddr[(_gastAiDevInfo[AinDevId].stDevAttr.u32ChnCnt + u32SrcChnIdx) * (u32CopySize / sizeof(MI_S16)) + u32idx]);
                        MI_AI_SRC_BUG_ON(2307, &ps16SrcAddr[u32SrcDmaOffset + u32SrcChnIdx + u32idx * u32ChnCnt]);
                        ps16DestAddr[(_gastAiDevInfo[AinDevId].stDevAttr.u32ChnCnt + u32SrcChnIdx) * (u32CopySize / sizeof(MI_S16)) + u32idx] = ps16SrcAddr[u32SrcDmaOffset + u32SrcChnIdx + u32idx * u32ChnCnt];
                    }
                }
            }
        }
    }

    pstOutputBufInfo->stRawData.u32ContentSize = u32BufSize;

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_AI_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    return E_MI_SYS_TASK_DONE;
}

static mi_sys_TaskStatus_e _MI_AI_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                        MI_U32 u32MillsecAfterTaskEnqueue, void *pUsrData)
{
    return E_MI_SYS_TASK_DONE;
}

static MI_S32 _MI_AI_BarrierAsyncOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData)
{
    return MI_SUCCESS;
}

/* The worker thread and MI_AI_IMPL_Disable: nothing is freed or closed while it is in use. */
static void _MI_AI_LockDev(_MI_AI_DevInfo_t *pstDevInfo)
{
    CamOsMutexLock(&pstDevInfo->stMhalLock);
    CamOsMutexLock(&pstDevInfo->stDmaBufLock);
    CamOsMutexLock(&pstDevInfo->stTmpBufLock);
}

static void _MI_AI_UnlockDev(_MI_AI_DevInfo_t *pstDevInfo)
{
    CamOsMutexUnlock(&pstDevInfo->stTmpBufLock);
    CamOsMutexUnlock(&pstDevInfo->stDmaBufLock);
    CamOsMutexUnlock(&pstDevInfo->stMhalLock);
}

static MI_BOOL _MI_AI_DevIsReady(_MI_AI_DevInfo_t *pstDevInfo)
{
    return pstDevInfo->bInitMhal && pstDevInfo->pu8TempBufAddr && pstDevInfo->pVirBufAddr;
}

static mi_sys_TaskStatus_e _MI_AI_EnqueueOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_U64 u64Pts;
    _MI_AI_DevInfo_t *pstDevInfo   = (_MI_AI_DevInfo_t *)pUsrData;
    MI_U32 u32ChnId                = pstOutputTask->u32ChnId;
    MI_U32 u32ChnIdx;
    MI_U32 u32ChnCnt = pstDevInfo->stDevAttr.u32ChnCnt;
    MI_U32 u32BitWidthByte;
    MI_AUDIO_BitWidth_e eBitWidth = pstDevInfo->stDevAttr.eBitwidth;
    MI_U32 u32ChnCopySize         = 0;
    MI_U32 u32SrcChnCnt;
    MI_U64 u64PtsDiff, u64CompareTime;
    MI_S32 s32Ret;

    DBG_ENTER_ARG(2368, "[Dev%d Chn%d] Enter!\n", pstDevInfo->AiDevId, u32ChnId);
    MI_AI_TRANS_BITWIDTH_TO_BYTE(2369, eBitWidth, u32BitWidthByte);

    if (NULL == pstOutputTask)
    {
        DBG_EXIT_ARG(2376, "[Dev%d Chn%d] pstOutputTask = NULL.\n", pstDevInfo->AiDevId, u32ChnId);
        return E_MI_SYS_TASK_DROP;
    }

    if (NULL == pstOutputTask->pastOutputPortBufInfo[0])
    {
        DBG_EXIT_ARG(2382, "[Dev%d Chn%d] pastOutputPortBufInfo = NULL.\n", pstDevInfo->AiDevId, u32ChnId);
        return E_MI_SYS_TASK_DROP;
    }

    if ((FALSE == pstDevInfo->astChanInfo[u32ChnId].bChanEnable) || (FALSE == pstDevInfo->astChanInfo[u32ChnId].bPortEnable))
    {
        DBG_EXIT_ARG(2388, "[Dev%d Chn%d] Channel has not enable.\n", pstDevInfo->AiDevId, u32ChnId);
        return E_MI_SYS_TASK_DROP;
    }

    if (pstDevInfo->u32ChnBufferSize != pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u32BufSize)
    {
        DBG_EXIT_ARG(2397, "[Dev%d Chn%d] u32ChnBufferSize[%d] != u32BufSize[%d].\n", pstDevInfo->AiDevId, u32ChnId,
                     pstDevInfo->u32ChnBufferSize, pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u32BufSize);
        return E_MI_SYS_TASK_DROP;
    }

    if ((E_MI_AUDIO_SOUND_MODE_MONO == pstDevInfo->stDevAttr.eSoundmode) && (pstDevInfo->astChanInfo[u32ChnId].bExtAecSndChn))
    {
        DBG_EXIT_ARG(2404, "[Dev%d Chn%d] Channel is Ext Aec Sound Chn.\n", pstDevInfo->AiDevId, u32ChnId);
        return E_MI_SYS_TASK_DROP;
    }

    if ((TRUE == pstDevInfo->astChanInfo[u32ChnId].bChanEnable)
        && ((E_MI_AUDIO_SOUND_MODE_MONO == pstDevInfo->stDevAttr.eSoundmode)
            || (E_MI_AUDIO_SOUND_MODE_STEREO == pstDevInfo->stDevAttr.eSoundmode)
            || ((E_MI_AUDIO_SOUND_MODE_QUEUE == pstDevInfo->stDevAttr.eSoundmode) && (0 == u32ChnId))))
    {
        pstDevInfo->astChanInfo[u32ChnId].u32ReadTotalFrmCnt++;
        s32Ret = _MI_AI_DeinterleaveData(pstOutputTask->pastOutputPortBufInfo[0], pstDevInfo, u32ChnId);
        if (MI_SUCCESS != s32Ret)
        {
            return E_MI_SYS_TASK_DROP;
        }

        if ((E_MI_AUDIO_SOUND_MODE_MONO == pstDevInfo->stDevAttr.eSoundmode) || (E_MI_AUDIO_SOUND_MODE_STEREO == pstDevInfo->stDevAttr.eSoundmode))
        {
            if (2 != pstDevInfo->AiDevId)
            {
                u32ChnCopySize = pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u32ContentSize / 2;
            }
            else
            {
                u32ChnCopySize = pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u32ContentSize;
            }
        }
        else if (E_MI_AUDIO_SOUND_MODE_QUEUE == pstDevInfo->stDevAttr.eSoundmode)
        {
            if (2 != pstDevInfo->AiDevId)
            {
                if (1 == _gastAiDevInfo[pstDevInfo->AiDevId].stDevAttr.u32ChnCnt)
                {
                    u32SrcChnCnt = 1;
                }
                else
                {
                    u32SrcChnCnt = 2;
                }
                u32ChnCopySize = pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u32ContentSize
                                 / (pstDevInfo->stDevAttr.u32ChnCnt + u32SrcChnCnt) * pstDevInfo->stDevAttr.u32ChnCnt;
            }
            else
            {
                u32ChnCopySize = pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u32ContentSize;
            }
        }

        mi_sys_GetCurPts(&u64Pts);
        pstOutputTask->pastOutputPortBufInfo[0]->u64Pts = pstDevInfo->u64AiHwStartPts;
        if (0 != pstDevInfo->astChanInfo[u32ChnId].u64LastPts)
        {
            u64PtsDiff     = u64Pts - pstDevInfo->astChanInfo[u32ChnId].u64LastPts;
            u64CompareTime = (MI_U64)pstDevInfo->stDevAttr.u32PtNumPerFrm * 1000000 * 3 / pstDevInfo->stDevAttr.eSamplerate;
            if (u64PtsDiff > u64CompareTime)
            {
                DBG_INFO(2477, "Compare time[%llu]us, pts diff[%llu].Maybe it's not working properly.\n", u64CompareTime, u64PtsDiff);
            }
        }
        pstDevInfo->astChanInfo[u32ChnId].u64LastPts = u64Pts;
        pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u64SeqNum = pstDevInfo->astChanInfo[u32ChnId].u64BufIndex++;

        if (TRUE == _gastAiDumpInfo[pstDevInfo->AiDevId].bDumpEnable)
        {
            if ((E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfo[pstDevInfo->AiDevId].stDevAttr.eSoundmode)
                || (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfo[pstDevInfo->AiDevId].stDevAttr.eSoundmode))
            {
                _MI_AI_DumpPcm(&_gastAiDumpInfo[pstDevInfo->AiDevId], u32ChnId,
                               pstOutputTask->pastOutputPortBufInfo[0]->stRawData.pVirAddr, u32ChnCopySize);
            }
            else if (E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfo[pstDevInfo->AiDevId].stDevAttr.eSoundmode)
            {
                for (u32ChnIdx = 0; u32ChnIdx < u32ChnCnt; u32ChnIdx++)
                {
                    _MI_AI_DumpPcm(&_gastAiDumpInfo[pstDevInfo->AiDevId], u32ChnIdx,
                                   pstOutputTask->pastOutputPortBufInfo[0]->stRawData.pVirAddr + u32ChnIdx * (u32ChnCopySize / u32ChnCnt),
                                   u32ChnCopySize / u32ChnCnt);
                }
            }
        }
    }

    DBG_EXIT_ARG(2568, "[Dev%d Chn%d] Exit!\n", pstDevInfo->AiDevId, u32ChnId);
    return E_MI_SYS_TASK_DONE;
}

static mi_sys_TaskStatus_e _MI_AI_EnqueueAsyncOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    _MI_AI_DevInfo_t *pstDevInfo = (_MI_AI_DevInfo_t *)pUsrData;
    mi_sys_TaskStatus_e eStatus  = E_MI_SYS_TASK_DROP;

    _MI_AI_LockDev(pstDevInfo);
    if (_MI_AI_DevIsReady(pstDevInfo))
    {
        eStatus = _MI_AI_EnqueueOutputTask(pstMHALCMDQ, pstOutputTask, pUsrData);
    }
    _MI_AI_UnlockDev(pstDevInfo);

    return eStatus;
}

static MI_S32 _MI_AI_PollOutputTaskConfig(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig,
                                          MI_U32 u32TimeoutMs, void *pUsrData)
{
    MI_U32 u32ChnID, u32PortId;
    _MI_AI_DevInfo_t *pstDevInfo = (_MI_AI_DevInfo_t *)pUsrData;
    MI_S32 s32ReadChnDataActualSize;
    MI_U32 u32ChnCnt = pstDevInfo->stDevAttr.u32ChnCnt;
    MI_U32 u32BitWidthByte;
    MI_U32 u32SamplesPerFrm       = pstDevInfo->stDevAttr.u32PtNumPerFrm;
    MI_AUDIO_BitWidth_e eBitWidth = pstDevInfo->stDevAttr.eBitwidth;
    MI_U32 u32AiDmaDataSize       = 0;
    MI_S32 s32Ret                 = MI_SUCCESS;
    MI_U32 u32CopyDataSizeMax;
    MI_U32 u32DmaReservedSize;
    MI_S32 s32ReadActualSize = 0;
    MI_U64 u64CurPts;
    MI_U32 u32SrcChnCnt     = 0;
    MI_U32 u32UselessChnCnt = 0;
    MI_U32 u32BufAiChnCnt = 0;
    MI_U32 u32BufSrcChnCnt = 0;
    MI_U64 u64Duration;

    DBG_ENTER_ARG(2596, "[Dev%d Chn%d] Enter.\n", pstDevInfo->AiDevId, pstDevInfo->u32CurProcessChn);
    MI_AI_TRANS_BITWIDTH_TO_BYTE(2597, eBitWidth, u32BitWidthByte);

    if (E_MI_AUDIO_SOUND_MODE_STEREO == pstDevInfo->stDevAttr.eSoundmode)
    {
        u32ChnCnt *= 2;
    }

    u32CopyDataSizeMax = pstDevInfo->u32TmpBufSize;

    if ((FALSE == pstDevInfo->bDevAttrSet) || (FALSE == pstDevInfo->bDevEnable))
    {
        DBG_EXIT_ARG(2611, "[Dev%d Chn%d]Device has not been enable or set attr.\n", pstDevInfo->AiDevId, pstDevInfo->u32CurProcessChn);
        return ENOSPC;
    }

    u32ChnID = pstDevInfo->u32CurProcessChn;
    MI_SYS_BUG_ON(2617, u32ChnID >= MI_AI_MAX_CHN_NUM);

    if ((0 == u32ChnID) && (FALSE == pstDevInfo->bInitAiPts))
    {
        if (FALSE == pstDevInfo->bInitStartPcmIn)
        {
            s32Ret = MHAL_AUDIO_StartPcmIn(pstDevInfo->AiDevId);
            if (MI_SUCCESS == s32Ret)
            {
                pstDevInfo->bInitStartPcmIn = TRUE;
                pstDevInfo->bInitAiPts      = TRUE;
            }
            else
            {
                pstDevInfo->bInitStartPcmIn = FALSE;
                DBG_ERR(2633, "Start Pcm In error num:%d.\n", s32Ret);
            }
        }

        if (FALSE == pstDevInfo->bInitStartPcmIn)
        {
            DBG_EXIT_ARG(2641, "[Dev%d Chn%d] Failed to start pcm in.\n", pstDevInfo->AiDevId, pstDevInfo->u32CurProcessChn);
            return ENOSPC;
        }
    }

    if (FALSE == pstDevInfo->bInitStartPcmIn)
    {
        DBG_EXIT_ARG(2652, "[Dev%d Chn%d] Dev never start pcm in.\n", pstDevInfo->AiDevId, pstDevInfo->u32CurProcessChn);
        return ENOSPC;
    }

    if ((0 == pstDevInfo->AiDevId) || (1 == pstDevInfo->AiDevId) || (3 == pstDevInfo->AiDevId))
    {
        if (1 == u32ChnCnt)
        {
            u32SrcChnCnt = 1;
        }
        else if (2 == u32ChnCnt)
        {
            u32SrcChnCnt = 2;
        }

        if ((1 == pstDevInfo->AiDevId) && (4 == u32ChnCnt))
        {
            u32SrcChnCnt     = 2;
            u32UselessChnCnt = 2;
        }
    }
    else if ((4 == pstDevInfo->AiDevId) || (5 == pstDevInfo->AiDevId))
    {
        u32SrcChnCnt     = 2;
        u32UselessChnCnt = 2;
    }

    if (0 == u32ChnID)
    {
        s32ReadChnDataActualSize = u32SamplesPerFrm * u32BitWidthByte * (u32ChnCnt + u32SrcChnCnt + u32UselessChnCnt);
        u32DmaReservedSize = 2 * u32BitWidthByte * (u32ChnCnt + u32SrcChnCnt + u32UselessChnCnt);
        MI_SYS_BUG_ON(2702, s32ReadChnDataActualSize > u32CopyDataSizeMax);

        _MI_AI_CHECK_XRUN(pstDevInfo->AiDevId);
        s32Ret = MHAL_AUDIO_GetPcmInCurrDataLen(pstDevInfo->AiDevId, &u32AiDmaDataSize);
        if ((MI_SUCCESS != s32Ret) || (0 == u32AiDmaDataSize))
        {
            pstDevInfo->u32ChnBufferSize = 0;
            _MI_AI_CHECK_XRUN(pstDevInfo->AiDevId);
            DBG_EXIT_ARG(2713, "[Dev%d Chn%d] The result of MHAL_AUDIO_GetPcmInCurrDataLen may be XRUN!s32Ret[%d],                             u32AiDmaDataSize[%d]\n",
                         pstDevInfo->AiDevId, pstDevInfo->u32CurProcessChn, s32Ret, u32AiDmaDataSize);
            return ENOSPC;
        }

        if (u32AiDmaDataSize < s32ReadChnDataActualSize + u32DmaReservedSize)
        {
            pstDevInfo->u32CurProcessChn = 0;
            DBG_EXIT_ARG(2723, "[Dev%d Chn%d] Dma data size is not enough.u32AiDmaDataSize[%d], s32ReadChnDataActualSize[%d]\n",
                         pstDevInfo->AiDevId, pstDevInfo->u32CurProcessChn, u32AiDmaDataSize, s32ReadChnDataActualSize);
            return ENOSPC;
        }

        if (pstDevInfo->bInitAiPts)
        {
            mi_sys_GetCurPts(&u64CurPts);
            u64Duration = (MI_U64)(u32AiDmaDataSize - s32ReadChnDataActualSize) * 1000000 / u32BitWidthByte / (u32ChnCnt + u32SrcChnCnt + u32UselessChnCnt)
                          / pstDevInfo->stDevAttr.eSamplerate;
            pstDevInfo->u64AiHwStartPts = u64CurPts - u64Duration;
        }

        if (pstDevInfo->bInitStartPcmIn)
        {
            _MI_AI_CHECK_XRUN(pstDevInfo->AiDevId);
        }

        if (pstDevInfo->bInitStartPcmIn)
        {
            s32ReadActualSize = MHAL_AUDIO_ReadDataIn(pstDevInfo->AiDevId, pstDevInfo->pu8TempBufAddr, s32ReadChnDataActualSize, TRUE);
            if (s32ReadActualSize > 0)
            {
                pstDevInfo->bReadDataSuccess = TRUE;
                if (s32ReadActualSize != s32ReadChnDataActualSize)
                {
                    DBG_WRN(2766, "s32ReadActualSize:%d, s32ReadChnDataActualSize:%d.\n", s32ReadActualSize, s32ReadChnDataActualSize);
                }
            }
            else
            {
                _MI_AI_CHECK_XRUN(pstDevInfo->AiDevId);
                pstDevInfo->bReadDataSuccess = FALSE;
                DBG_WRN(2773, "s32ReadActualSize = %d.\n", s32ReadActualSize);
            }
        }
        else
        {
            pstDevInfo->bReadDataSuccess = FALSE;
        }

        if (FALSE == pstDevInfo->bReadDataSuccess)
        {
            pstDevInfo->u32CurProcessChn = 0;
            DBG_EXIT_ARG(2786, "[Dev%d Chn%d] Failed to read data from mhal.\n", pstDevInfo->AiDevId, pstDevInfo->u32CurProcessChn);
            return ENOSPC;
        }

        if (TRUE == _gastAiDumpInfo[pstDevInfo->AiDevId].bDumpEnable)
        {
            _gastAiDumpInfo[pstDevInfo->AiDevId].u32Count++;
            _gastAiDumpInfo[pstDevInfo->AiDevId].u32TotalSize += s32ReadActualSize / (u32ChnCnt + u32SrcChnCnt + u32UselessChnCnt);
            if (0 == _gastAiDumpInfo[pstDevInfo->AiDevId].u32Count % 100)
            {
                CamOsPrintf("MI AI Dump, Frame Count:%d, TotalSize:%d\n", _gastAiDumpInfo[pstDevInfo->AiDevId].u32Count,
                            _gastAiDumpInfo[pstDevInfo->AiDevId].u32TotalSize);
            }
        }

        if (TRUE == _gastAiDumpMhalChnInfo[pstDevInfo->AiDevId].bDumpMhalChnEnable)
        {
            _MI_AI_DumpAllChnData(&_gastAiDumpMhalChnInfo[pstDevInfo->AiDevId], (MI_S16 *)pstDevInfo->pu8TempBufAddr, s32ReadChnDataActualSize);
        }

        if (E_MI_AUDIO_SOUND_MODE_MONO == pstDevInfo->stDevAttr.eSoundmode)
        {
            u32BufAiChnCnt = 1;
            if (2 != pstDevInfo->AiDevId)
            {
                u32BufSrcChnCnt = 1;
            }
            else
            {
                u32BufSrcChnCnt = 0;
            }
        }
        else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstDevInfo->stDevAttr.eSoundmode)
        {
            u32BufAiChnCnt = 2;
            if (2 != pstDevInfo->AiDevId)
            {
                u32BufSrcChnCnt = 2;
            }
            else
            {
                u32BufSrcChnCnt = 0;
            }
        }
        else if (E_MI_AUDIO_SOUND_MODE_QUEUE == pstDevInfo->stDevAttr.eSoundmode)
        {
            u32BufAiChnCnt = _gastAiDevInfo[pstDevInfo->AiDevId].stDevAttr.u32ChnCnt;
            if (2 != pstDevInfo->AiDevId)
            {
                if (1 == u32BufAiChnCnt)
                {
                    u32BufSrcChnCnt = 1;
                }
                else
                {
                    u32BufSrcChnCnt = 2;
                }
            }
            else
            {
                u32BufSrcChnCnt = 0;
            }
        }

        pstDevInfo->u32ChnBufferSize = s32ReadActualSize / (u32ChnCnt + u32SrcChnCnt + u32UselessChnCnt) * (u32BufAiChnCnt + u32BufSrcChnCnt);
    }

    if ((E_MI_AUDIO_SOUND_MODE_MONO == pstDevInfo->stDevAttr.eSoundmode) || (E_MI_AUDIO_SOUND_MODE_STEREO == pstDevInfo->stDevAttr.eSoundmode))
    {
        pstDevInfo->u32CurProcessChn++;
        if (E_MI_AUDIO_SOUND_MODE_MONO == pstDevInfo->stDevAttr.eSoundmode)
        {
            if ((pstDevInfo->u32CurProcessChn < MI_AI_MAX_CHN_NUM) && (pstDevInfo->astChanInfo[pstDevInfo->u32CurProcessChn].bExtAecSndChn))
            {
                pstDevInfo->u32CurProcessChn++;
            }
        }
        if (pstDevInfo->stDevAttr.u32ChnCnt == pstDevInfo->u32CurProcessChn)
        {
            pstDevInfo->u32CurProcessChn = 0;
        }
    }
    else if (E_MI_AUDIO_SOUND_MODE_QUEUE == pstDevInfo->stDevAttr.eSoundmode)
    {
        pstDevInfo->u32CurProcessChn = 0;
    }

    if ((FALSE == pstDevInfo->astChanInfo[u32ChnID].bChanEnable) || (FALSE == pstDevInfo->astChanInfo[u32ChnID].bPortEnable)
        || (pstDevInfo->astChanInfo[u32ChnID].bExtAecSndChn))
    {
        DBG_EXIT_ARG(2894, "[Dev%d Chn%d] This channel is disable or this channel is a external Aec sound channel.\n", pstDevInfo->AiDevId,
                     pstDevInfo->u32CurProcessChn);
        return ENOSPC;
    }

    pstOutBufConfig->u32ChnId                                       = u32ChnID;
    pstOutBufConfig->bNeedAllocOutputBuf[0]                         = TRUE;
    pstOutBufConfig->astOutputPortPerfBufConfig[0].eBufType         = E_MI_SYS_BUFDATA_RAW;
    pstOutBufConfig->astOutputPortPerfBufConfig[0].u32Flags         = MI_SYS_MAP_VA;
    pstOutBufConfig->astOutputPortPerfBufConfig[0].stRawCfg.u32Size = pstDevInfo->u32ChnBufferSize;
    pstOutBufConfig->astOutputPortPerfBufConfig[0].u64TargetPts     = pstDevInfo->u64AiHwStartPts;
    DBG_EXIT_ARG(2905, "[Dev%d Chn%d] Exit!\n", pstDevInfo->AiDevId, pstDevInfo->u32CurProcessChn);

    return MI_SUCCESS;
}

static MI_S32 _MI_AI_OnPollingAsyncOutputTaskConfig(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig,
                                                    MI_U32 u32TimeoutMs, void *pUsrData)
{
    _MI_AI_DevInfo_t *pstDevInfo = (_MI_AI_DevInfo_t *)pUsrData;
    MI_S32 s32Ret                = ENODEV;

    _MI_AI_LockDev(pstDevInfo);
    if (_MI_AI_DevIsReady(pstDevInfo))
    {
        s32Ret = _MI_AI_PollOutputTaskConfig(pstMHALCMDQ, pstOutBufConfig, u32TimeoutMs, pUsrData);
    }
    _MI_AI_UnlockDev(pstDevInfo);

    return s32Ret;
}

static MI_S32 _MI_AI_CreateDevice(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    mi_sys_ModuleDevInfo_t stModInfo;
    MI_SYS_DRV_HANDLE hDevSysHandle = NULL;
    mi_sys_ModuleDevProcfsOps_t pstModuleProcfsOps;

    MI_AI_CHECK_DEVID(2927, AiDevId);

    memset(&stModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    stModInfo.eModuleId           = E_MI_MODULE_ID_AI;
    stModInfo.u32DevId            = AiDevId;
    stModInfo.u32DevChnNum        = MI_AI_MAX_CHN_NUM;
    stModInfo.u32DevInputPortNum  = 0;
    stModInfo.u32DevOutputPortNum = 1;
    stModInfo.u32DevPassNum       = 1;
    stModInfo.astDevPassOps[0].EnqueueAsyncOutputTask         = _MI_AI_EnqueueAsyncOutputTask;
    stModInfo.astDevPassOps[0].BarrierAsyncOutputTask         = _MI_AI_BarrierAsyncOutputTask;
    stModInfo.astDevPassOps[0].CheckOutputTaskStatus          = _MI_AI_CheckOutputTaskStatus;
    stModInfo.astDevPassOps[0].DequeueOutputTask              = _MI_AI_DequeueOutputTask;
    stModInfo.astDevPassOps[0].OnPollingAsyncOutputTaskConfig = _MI_AI_OnPollingAsyncOutputTaskConfig;
    stModInfo.astDevPassOps[0].reject_cmdq                    = TRUE;

    memset(&pstModuleProcfsOps, 0, sizeof(mi_sys_ModuleDevProcfsOps_t));
    pstModuleProcfsOps.OnDumpDevAttr       = _MI_AI_IMPL_OnDumpDevAttr;
    pstModuleProcfsOps.OnDumpChannelAttr   = _MI_AI_IMPL_OnDumpChannelAttr;
    pstModuleProcfsOps.OnDumpInputPortAttr = _MI_AI_IMPL_OnDumpInputPortAttr;
    pstModuleProcfsOps.OnDumpOutPortAttr   = _MI_AI_IMPL_OnDumpOutputPortAttr;
    pstModuleProcfsOps.OnHelp              = _MI_AI_IMPL_OnHelp;

    hDevSysHandle = mi_sys_RegisterDev(&stModInfo, &_gastAiDevInfo[AiDevId], &pstModuleProcfsOps,
                                       MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (NULL == hDevSysHandle)
    {
        DBG_ERR(2967, "MI AI device %d fail to register dev.\n", AiDevId);
        return MI_AI_ERR_BUSY;
    }
    _gastAiDevInfo[AiDevId].hDevSysHandle = hDevSysHandle;
    mi_sys_RegistCommand("dump", 2, _MI_AI_ProcDumpPcm, hDevSysHandle);
    mi_sys_RegistCommand("dump_mhal_chn", 2, _MI_AI_ProcDumpMhalChn, hDevSysHandle);
    mi_sys_RegistCommand("set_ai_volume", 3, _MI_AI_ProcSetAiVolume, hDevSysHandle);

    DBG_EXIT_OK(2979);
    return s32Ret;
}

static MI_S32 _MI_AI_DestroyDevice(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(3118, AiDevId);
    s32Ret = mi_sys_UnRegisterDev(_gastAiDevInfo[AiDevId].hDevSysHandle);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2999, "MI AI device %d fail to unregister dev.\n", AiDevId);
    }

    return s32Ret;
}

/* An echo channel is chosen for the number of channels the device had then. */
static void _MI_AI_IMPL_DropLostExtAecChn(_MI_AI_DevInfo_t *pstDevInfo, MI_U32 u32ChnCnt)
{
    MI_U32 u32i;

    for (u32i = 0; u32i < MI_AI_MAX_CHN_NUM; u32i++)
    {
        if ((u32i >= u32ChnCnt) || (pstDevInfo->astChanInfo[u32i].stAiExtAecAttr.AiAecSndChn >= u32ChnCnt))
        {
            pstDevInfo->astChanInfo[u32i].stAiExtAecAttr.bEnableExtAec = FALSE;
        }
        if (u32i >= u32ChnCnt)
        {
            pstDevInfo->astChanInfo[u32i].bExtAecSndChn = FALSE;
        }
    }
}

static MI_S32 _MI_AI_IMPL_InitData(_MI_AI_DevInfo_t *pstData, MI_AUDIO_DEV AiDevId)
{
    memset(pstData, 0, sizeof(_MI_AI_DevInfo_t));
    pstData->AiDevId = AiDevId;
    CamOsMutexInit(&pstData->stMhalLock);
    CamOsMutexInit(&pstData->stDmaBufLock);
    CamOsMutexInit(&pstData->stTmpBufLock);

    return MI_SUCCESS;
}

MI_S32 _MI_AI_Init(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AUDIO_DEV AiDevId;
    MI_U8 u8ChnIdx;

    for (AiDevId = 0; AiDevId < MI_AI_MAX_DEV_NUM; AiDevId++)
    {
        _MI_AI_IMPL_InitData(&_gastAiDevInfo[AiDevId], AiDevId);
    }

    s32Ret = MHAL_AUDIO_Init(NULL);
    if (MI_SUCCESS == s32Ret)
    {
        DBG_INFO(3052, "MI_AI init success. \n");
    }
    else
    {
        DBG_ERR(3056, "MI_AI init fail. \n");
    }

    for (u8ChnIdx = 0; u8ChnIdx < 2; u8ChnIdx++)
    {
        s32Ret = MHAL_AUDIO_SetAdcGain(0, 2, u8ChnIdx);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(3067, "Failed to init adc gain.\n");
            break;
        }
        s32Ret = MHAL_AUDIO_SetGainIn(0, 0, u8ChnIdx);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(3074, "Failed to init digital gain.\n");
            break;
        }
    }

    for (u8ChnIdx = 0; u8ChnIdx < 4; u8ChnIdx++)
    {
        s32Ret = MHAL_AUDIO_SetDmicGain(1, 0, u8ChnIdx);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(3086, "Failed to init dmic gain.\n");
            break;
        }
    }

    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3094, "Failed to init Ai Gain.\n");
    }
    else
    {
        CamOsPrintf("[%s:%d] Init Ai Gain.\n", __func__, 3098);
    }

    return s32Ret;
}

MI_S32 _MI_AI_DeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AUDIO_DEV AiDevId;
    MI_S32 s32ChanlIdx;

    for (AiDevId = 0; AiDevId < MI_AI_MAX_DEV_NUM; AiDevId++)
    {
        for (s32ChanlIdx = 0; s32ChanlIdx < MI_AI_MAX_CHN_NUM; s32ChanlIdx++)
        {
            if (TRUE == _gastAiDevInfo[AiDevId].astChanInfo[s32ChanlIdx].bChanEnable)
            {
                s32Ret = MI_AI_IMPL_DisableChn(AiDevId, s32ChanlIdx);
                if (MI_SUCCESS != s32Ret)
                {
                    DBG_ERR(3128, "Dev%d Chn%d MI_AI_IMPL_DisableChn failed.\n", AiDevId, s32ChanlIdx);
                }
            }
        }

        if (TRUE == _gastAiDevInfo[AiDevId].bDevEnable)
        {
            s32Ret = MI_AI_IMPL_Disable(AiDevId);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(3138, "Dev%d MI_AI_IMPL_Disable failed.\n", AiDevId);
            }
        }
    }

    if (MI_SUCCESS == s32Ret)
    {
        DBG_INFO(3154, "MI_AI Deinit success. \n");
    }
    else
    {
        DBG_ERR(3158, "MI_AI Deinit fail.\n");
    }

    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_AllocDmaBuffer(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32BlkSize;
    MI_U32 u32BitWidthByte;
    const MI_SYSCFG_MmapInfo_t *pstMmapInfo = NULL;
    MI_U8 u8PrivatePoolName[64];

    MI_AI_TRANS_BITWIDTH_TO_BYTE(3174, _gastAiDevInfo[AiDevId].stDevAttr.eBitwidth, u32BitWidthByte);

    if ((0 != DmaBufferSize) && (0 == DmaBufferSize % 2048))
    {
        DBG_INFO(3181, "Use dma buffer size from customer!!!\n");
        DBG_INFO(3182, "Dma Buffer Size:%u\n", DmaBufferSize);
        u32BlkSize = DmaBufferSize;
    }
    else
    {
        DBG_INFO(3187, "Use dma buffer size from SDK setting!!!\n");
        u32BlkSize = _gastAiDevInfo[AiDevId].stDevAttr.eSamplerate * u32BitWidthByte * 8;
        u32BlkSize = (u32BlkSize / 8 + 1) * 8;
        if (u32BlkSize >= 256 * 1024)
        {
            u32BlkSize = 256 * 1024;
        }
        else if (u32BlkSize >= 128 * 1024)
        {
            u32BlkSize = 128 * 1024;
        }
        else
        {
            u32BlkSize = 64 * 1024;
        }
    }

    _gastAiDevInfo[AiDevId].u32DmaBufSize = u32BlkSize;

    MI_SYSCFG_GetMmapInfo("E_MMAP_ID_AI", &pstMmapInfo);
    if ((NULL != pstMmapInfo) && (_gastAiDevInfo[AiDevId].u32DmaBufSize <= pstMmapInfo->u32Size))
    {
        DBG_INFO(3211, "AI Addr =  0x%x \n", pstMmapInfo->u32Addr);
        DBG_INFO(3212, "AI size =  0x%x \n", pstMmapInfo->u32Size);
        _gastAiDevInfo[AiDevId].u64PhyBufAddr = pstMmapInfo->u32Addr;
    }
    else
    {
        memset(u8PrivatePoolName, 0, sizeof(u8PrivatePoolName));
        snprintf(u8PrivatePoolName, sizeof(u8PrivatePoolName) - 1, "ai-Dev%d-dma", AiDevId);
        s32Ret = mi_sys_PrivateDevChnHeapAlloc(E_MI_MODULE_ID_AI, AiDevId, 0, u8PrivatePoolName, u32BlkSize,
                                               &_gastAiDevInfo[AiDevId].u64PhyBufAddr, FALSE);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(3230, "Dev%d fail to alloc sys private device channel heap!!!\n", AiDevId);
            return s32Ret;
        }
    }

    _gastAiDevInfo[AiDevId].pVirBufAddr = mi_sys_Vmap(_gastAiDevInfo[AiDevId].u64PhyBufAddr, u32BlkSize, FALSE);
    if (NULL == _gastAiDevInfo[AiDevId].pVirBufAddr)
    {
        DBG_ERR(3238, "Dev%d fail to vmap alloc buffer!!!\n", AiDevId);
        goto FREE_MMA_BUF;
    }

    DBG_INFO(3243, "ai mma buffer addr, phy addr[%llu] vir addr[%p], phy[%llu] vir[%d].\n", _gastAiDevInfo[AiDevId].u64PhyBufAddr,
             _gastAiDevInfo[AiDevId].pVirBufAddr, _gastAiDevInfo[AiDevId].u64PhyBufAddr % 8, (MI_U32)_gastAiDevInfo[AiDevId].pVirBufAddr % 8);
    memset(_gastAiDevInfo[AiDevId].pVirBufAddr, 0, u32BlkSize);
    return s32Ret;

FREE_MMA_BUF:
    if ((NULL != pstMmapInfo) && (_gastAiDevInfo[AiDevId].u32DmaBufSize <= pstMmapInfo->u32Size))
    {
        DBG_INFO(3250, "AI Free buffer =  0x%x \n", pstMmapInfo->u32Addr);
    }
    else
    {
        s32Ret = mi_sys_PrivateDevChnHeapFree(E_MI_MODULE_ID_AI, AiDevId, 0, _gastAiDevInfo[AiDevId].u64PhyBufAddr);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(3257, "Dev%d fail to free sys private device channel heap!!!", AiDevId);
        }
    }

    return MI_AI_ERR_NOMEM;
}

static MI_S32 _MI_AI_IMPL_FreeDmaBuffer(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret                           = MI_SUCCESS;
    const MI_SYSCFG_MmapInfo_t *pstMmapInfo = NULL;

    MI_AI_CHECK_DEVID(3274, AiDevId);

    CamOsMutexLock(&_gastAiDevInfo[AiDevId].stDmaBufLock);
    mi_sys_UnVmap(_gastAiDevInfo[AiDevId].pVirBufAddr);
    _gastAiDevInfo[AiDevId].pVirBufAddr = NULL;

    MI_SYSCFG_GetMmapInfo("E_MMAP_ID_AI", &pstMmapInfo);
    if ((NULL != pstMmapInfo) && (_gastAiDevInfo[AiDevId].u32DmaBufSize <= pstMmapInfo->u32Size))
    {
        DBG_INFO(3281, "AI Free buffer =  0x%x \n", pstMmapInfo->u32Addr);
    }
    else
    {
        s32Ret = mi_sys_PrivateDevChnHeapFree(E_MI_MODULE_ID_AI, AiDevId, 0, _gastAiDevInfo[AiDevId].u64PhyBufAddr);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(3288, "Dev%d fail to free sys private device channel heap!!!\n", AiDevId);
        }
        _gastAiDevInfo[AiDevId].u64PhyBufAddr = 0;
    }
    CamOsMutexUnlock(&_gastAiDevInfo[AiDevId].stDmaBufLock);

    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_InitMhal(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnCnt;
    MI_U32 u32BitWidthByte;
    MHAL_AUDIO_PcmCfg_t stDmaConfig;
    MHAL_AUDIO_I2sCfg_t stI2sConfig;
    MHAL_AUDIO_DEV AinDevId;

    MI_AI_CHECK_BITWIDTH(3305, _gastAiDevInfo[AiDevId].stDevAttr.eBitwidth);

    if ((E_MI_AUDIO_SAMPLE_RATE_8000 != _gastAiDevInfo[AiDevId].stDevAttr.eSamplerate)
        && (E_MI_AUDIO_SAMPLE_RATE_16000 != _gastAiDevInfo[AiDevId].stDevAttr.eSamplerate)
        && (E_MI_AUDIO_SAMPLE_RATE_32000 != _gastAiDevInfo[AiDevId].stDevAttr.eSamplerate)
        && (E_MI_AUDIO_SAMPLE_RATE_48000 != _gastAiDevInfo[AiDevId].stDevAttr.eSamplerate))
    {
        DBG_ERR(3313, "Dev%d Ai does not support this samplerate[%d]!!!\n", AiDevId, _gastAiDevInfo[AiDevId].stDevAttr.eSamplerate);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }

    AinDevId = AiDevId;
    if (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
    {
        u32ChnCnt = _gastAiDevInfo[AiDevId].stDevAttr.u32ChnCnt * 2;
    }
    else if ((E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
             || (E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode))
    {
        u32ChnCnt = _gastAiDevInfo[AiDevId].stDevAttr.u32ChnCnt;
    }
    else
    {
        u32ChnCnt = 0;
    }

    _gastAiDevInfo[AiDevId].bInterleaved = TRUE;

    memset(&stDmaConfig, 0, sizeof(MHAL_AUDIO_PcmCfg_t));
    stDmaConfig.eWidth       = _gastAiDevInfo[AiDevId].stDevAttr.eBitwidth;
    stDmaConfig.eRate        = _gastAiDevInfo[AiDevId].stDevAttr.eSamplerate;
    stDmaConfig.u16Channels  = u32ChnCnt;
    stDmaConfig.bInterleaved = _gastAiDevInfo[AiDevId].bInterleaved;
    MI_AI_TRANS_BITWIDTH_TO_BYTE(3334, stDmaConfig.eWidth, u32BitWidthByte);
    stDmaConfig.u32PeriodSize = _gastAiDevInfo[AiDevId].stDevAttr.u32PtNumPerFrm * stDmaConfig.u16Channels * u32BitWidthByte;
    stDmaConfig.phyDmaAddr    = _gastAiDevInfo[AiDevId].u64PhyBufAddr;
    stDmaConfig.u32BufferSize = _gastAiDevInfo[AiDevId].u32DmaBufSize;
    stDmaConfig.pu8DmaArea    = _gastAiDevInfo[AiDevId].pVirBufAddr;
    if ((4 == AiDevId) || (5 == AiDevId))
    {
        stDmaConfig.u16Channels = 2;
    }
    s32Ret = MHAL_AUDIO_ConfigPcmIn(AinDevId, &stDmaConfig);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3350, "Dev%d fail to call MHAL_AUDIO_ConfigPcmIn.\n", AiDevId);
        return s32Ret;
    }
    else
    {
        DBG_INFO(3355, "Dev%d MHAL_AUDIO_ConfigPcmIn success!!!\n", AiDevId);
    }

    if (2 == AiDevId)
    {
        memset(&stI2sConfig, 0, sizeof(MHAL_AUDIO_I2sCfg_t));
        stI2sConfig.eMode       = _gastAiDevInfo[AiDevId].stDevAttr.eWorkmode;
        stI2sConfig.eWidth      = _gastAiDevInfo[AiDevId].stDevAttr.eBitwidth;
        stI2sConfig.eFmt        = _gastAiDevInfo[AiDevId].stDevAttr.WorkModeSetting.stI2sConfig.eFmt;
        stI2sConfig.eMck        = E_MHAL_AUDIO_MCK_NULL;
        stI2sConfig.eRate       = _gastAiDevInfo[AiDevId].stDevAttr.eSamplerate;
        stI2sConfig.e4WireMode  = E_MHAL_AUDIO_4WIRE_ON;
        stI2sConfig.u16Channels = u32ChnCnt;
        if (stI2sConfig.u16Channels < 2)
        {
            stI2sConfig.u16Channels = 2;
        }
        if ((4 == AiDevId) || (5 == AiDevId))
        {
            stI2sConfig.u16Channels = 4;
        }
        s32Ret = MHAL_AUDIO_ConfigI2sIn(AinDevId, &stI2sConfig);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(3402, "Dev%d fail to call MHAL_AUDIO_ConfigI2sIn.\n", AiDevId);
            return s32Ret;
        }
        else
        {
            DBG_INFO(3407, "Dev%d MHAL_AUDIO_ConfigI2sIn success!!!\n", AiDevId);
        }
    }

    s32Ret = MHAL_AUDIO_OpenPcmIn(AinDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3414, "Dev%d fail to call MHAL_AUDIO_OpenPcmIn.\n", AiDevId);
        return s32Ret;
    }
    else
    {
        DBG_INFO(3419, "Dev%d MHAL_AUDIO_OpenPcmIn success!!!\n", AiDevId);
    }

    _gastAiDevInfo[AiDevId].bInitMhal = TRUE;
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_DeinitMhal(MI_AUDIO_DEV AiDevId, MI_BOOL bStop)
{
    MI_S32 s32Ret           = MI_SUCCESS;
    MHAL_AUDIO_DEV AinDevId;

    MI_AI_CHECK_DEVID(3430, AiDevId);

    AinDevId = AiDevId;
    if (bStop)
    {
        if (TRUE == _gastAiDevInfo[AiDevId].bInitStartPcmIn)
        {
            s32Ret = MHAL_AUDIO_StopPcmIn(AinDevId);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(3440, "Dev%d fail to call MHAL_AUDIO_StopPcmIn.\n", AiDevId);
                return s32Ret;
            }
        }
        _gastAiDevInfo[AiDevId].bInitStartPcmIn = FALSE;
    }

    s32Ret = MHAL_AUDIO_ClosePcmIn(AinDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3450, "Dev%d fail to call MHAL_AUDIO_ClosePcmIn.\n", AiDevId);
        return s32Ret;
    }

    _gastAiDevInfo[AiDevId].bInitMhal = FALSE;
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_InitTimer(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32i;

    if ((E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
        || (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode))
    {
        _gastAiDevInfo[AiDevId].u64WakeUpNsecs = (MI_U64)_gastAiDevInfo[AiDevId].stDevAttr.u32PtNumPerFrm * 1000000000
                                                 / _gastAiDevInfo[AiDevId].stDevAttr.eSamplerate
                                                 / _gastAiDevInfo[AiDevId].stDevAttr.u32ChnCnt / 2;
    }
    else if (E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
    {
        _gastAiDevInfo[AiDevId].u64WakeUpNsecs = (MI_U64)_gastAiDevInfo[AiDevId].stDevAttr.u32PtNumPerFrm * 1000000000
                                                 / _gastAiDevInfo[AiDevId].stDevAttr.eSamplerate / 2;
    }

    _gastAiDevInfo[AiDevId].u64WakeUpNsecs = (0 == _gastAiDevInfo[AiDevId].u64WakeUpNsecs) ? 10000000 : _gastAiDevInfo[AiDevId].u64WakeUpNsecs;

    mi_sys_GetCurPts(&_gastAiDevInfo[AiDevId].u64TriggerPts);
    _gastAiDevInfo[AiDevId].totalTriggerTime = 0;
    ai_timer_run[AiDevId] = true;
    for (u32i = 0; u32i < MI_AI_TIMER_NUM; u32i++)
    {
        _gastAiDevInfo[AiDevId].ai_fake_isr[u32i].u32TimerId   = u32i;
        _gastAiDevInfo[AiDevId].ai_fake_isr[u32i].triggerCount = 0;
        CamOsTimerInit(&_gastAiDevInfo[AiDevId].ai_fake_isr[u32i].stAiTimer);
        CamOsTimerAdd(&_gastAiDevInfo[AiDevId].ai_fake_isr[u32i].stAiTimer, 1, &_gastAiDevInfo[AiDevId].ai_fake_isr[u32i], mi_ai_timer_func);
    }

    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_DeinitTimer(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32i;

    spin_lock_bh(&ai_timer_lock);
    ai_timer_run[AiDevId] = false;
    for (u32i = 0; u32i < MI_AI_TIMER_NUM; u32i++)
    {
        CamOsTimerDelete(&_gastAiDevInfo[AiDevId].ai_fake_isr[u32i].stAiTimer);
    }
    spin_unlock_bh(&ai_timer_lock);
    /* CamOsTimerDelete() does not wait for a handler that runs */
    for (u32i = 0; u32i < MI_AI_TIMER_NUM; u32i++)
    {
        del_timer_sync((struct timer_list *)&_gastAiDevInfo[AiDevId].ai_fake_isr[u32i].stAiTimer);
    }

    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_AllocTmpBuffer(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32TempBufSize;
    MI_AUDIO_BitWidth_e eBitWidth = _gastAiDevInfo[AiDevId].stDevAttr.eBitwidth;
    MI_U32 u32SamplesPerFrm       = _gastAiDevInfo[AiDevId].stDevAttr.u32PtNumPerFrm;
    MI_U32 u32BitWidthByte;

    MI_AI_TRANS_BITWIDTH_TO_BYTE(3528, eBitWidth, u32BitWidthByte);
    u32TempBufSize = u32SamplesPerFrm * u32BitWidthByte * MI_AI_MAX_CHN_NUM;
    CamOsMutexLock(&_gastAiDevInfo[AiDevId].stTmpBufLock);
    _gastAiDevInfo[AiDevId].u32TmpBufSize  = u32TempBufSize;
    _gastAiDevInfo[AiDevId].pu8TempBufAddr = (MI_U8 *)CamOsMemAlloc(u32TempBufSize);
    if (NULL == _gastAiDevInfo[AiDevId].pu8TempBufAddr)
    {
        DBG_ERR(3537, "kmalloc tmp buffer failed.\n");
        s32Ret = MI_AI_ERR_NOMEM;
    }
    else
    {
        CamOsPrintf("[%s:%d] tmp buffer addr[%p].\n", __func__, 3542, _gastAiDevInfo[AiDevId].pu8TempBufAddr);
        memset(_gastAiDevInfo[AiDevId].pu8TempBufAddr, 0, u32TempBufSize);
    }
    CamOsMutexUnlock(&_gastAiDevInfo[AiDevId].stTmpBufLock);

    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_FreeTmpBuffer(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(3554, AiDevId);

    CamOsMutexLock(&_gastAiDevInfo[AiDevId].stTmpBufLock);
    if (NULL != _gastAiDevInfo[AiDevId].pu8TempBufAddr)
    {
        CamOsMemRelease(_gastAiDevInfo[AiDevId].pu8TempBufAddr);
        _gastAiDevInfo[AiDevId].pu8TempBufAddr = NULL;
        _gastAiDevInfo[AiDevId].u32TmpBufSize  = 0;
        CamOsPrintf("[%s:%d] free tmp buffer.\n", __func__, 3562);
    }
    CamOsMutexUnlock(&_gastAiDevInfo[AiDevId].stTmpBufLock);

    return s32Ret;
}

MI_BOOL _MI_AI_CheckChannelCount(MI_AUDIO_DEV AiDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_U8 u8AmicSupportChnCntMono[]        = {1, 2};
    MI_U8 u8AmicSupportChnCntStereo[]      = {1};
    MI_U8 u8DmicSupportChnCntMono[]        = {1, 2, 4};
    MI_U8 u8DmicSupportChnCntStereo[]      = {1, 2};
    MI_U8 u8NormalI2sSupportChnCntMono[]   = {2};
    MI_U8 u8NormalI2sSupportChnCntStereo[] = {1};
    MI_U8 u8AmicAndI2sSupportChnCntMono[]   = {4};
    MI_U8 u8AmicAndI2sSupportChnCntStereo[] = {2};
    MI_U8 u8DmicAndI2sSupportChnCntMono[]   = {4};
    MI_U8 u8DmicAndI2sSupportChnCntStereo[] = {2};
    MI_BOOL bFound                         = FALSE;
    MI_U8 *u8pChnCnt                       = NULL;
    MI_U8 u8ArraySize                      = 0;
    MI_U8 i                                = 0;

    if (0 == pstAttr->u32ChnCnt)
    {
        return FALSE;
    }

    if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAttr->eSoundmode) || (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAttr->eSoundmode))
    {
        if ((0 == AiDevId) || (3 == AiDevId))
        {
            u8pChnCnt   = u8AmicSupportChnCntMono;
            u8ArraySize = sizeof(u8AmicSupportChnCntMono) / sizeof(u8AmicSupportChnCntMono[0]);
        }
        else if (1 == AiDevId)
        {
            u8pChnCnt   = u8DmicSupportChnCntMono;
            u8ArraySize = sizeof(u8DmicSupportChnCntMono) / sizeof(u8DmicSupportChnCntMono[0]);
        }
        else if (2 == AiDevId)
        {
            if ((E_MI_AUDIO_MODE_I2S_MASTER == pstAttr->eWorkmode) || (E_MI_AUDIO_MODE_I2S_SLAVE == pstAttr->eWorkmode))
            {
                u8pChnCnt   = u8NormalI2sSupportChnCntMono;
                u8ArraySize = sizeof(u8NormalI2sSupportChnCntMono) / sizeof(u8NormalI2sSupportChnCntMono[0]);
            }
        }
        else if (4 == AiDevId)
        {
            u8pChnCnt   = u8AmicAndI2sSupportChnCntMono;
            u8ArraySize = sizeof(u8AmicAndI2sSupportChnCntMono) / sizeof(u8AmicAndI2sSupportChnCntMono[0]);
        }
        else if (5 == AiDevId)
        {
            u8pChnCnt   = u8DmicAndI2sSupportChnCntMono;
            u8ArraySize = sizeof(u8DmicAndI2sSupportChnCntMono) / sizeof(u8DmicAndI2sSupportChnCntMono[0]);
        }
    }
    else
    {
        if ((0 == AiDevId) || (3 == AiDevId))
        {
            u8pChnCnt   = u8AmicSupportChnCntStereo;
            u8ArraySize = sizeof(u8AmicSupportChnCntStereo) / sizeof(u8AmicSupportChnCntStereo[0]);
        }
        else if (1 == AiDevId)
        {
            u8pChnCnt   = u8DmicSupportChnCntStereo;
            u8ArraySize = sizeof(u8DmicSupportChnCntStereo) / sizeof(u8DmicSupportChnCntStereo[0]);
        }
        else if (2 == AiDevId)
        {
            if ((E_MI_AUDIO_MODE_I2S_MASTER == pstAttr->eWorkmode) || (E_MI_AUDIO_MODE_I2S_SLAVE == pstAttr->eWorkmode))
            {
                u8pChnCnt   = u8NormalI2sSupportChnCntStereo;
                u8ArraySize = sizeof(u8NormalI2sSupportChnCntStereo) / sizeof(u8NormalI2sSupportChnCntStereo[0]);
            }
        }
        else if (4 == AiDevId)
        {
            u8pChnCnt   = u8AmicAndI2sSupportChnCntStereo;
            u8ArraySize = sizeof(u8AmicAndI2sSupportChnCntStereo) / sizeof(u8AmicAndI2sSupportChnCntStereo[0]);
        }
        else if (5 == AiDevId)
        {
            u8pChnCnt   = u8DmicAndI2sSupportChnCntStereo;
            u8ArraySize = sizeof(u8DmicAndI2sSupportChnCntStereo) / sizeof(u8DmicAndI2sSupportChnCntStereo[0]);
        }
    }

    for (i = 0; i < u8ArraySize; i++)
    {
        if (u8pChnCnt[i] == pstAttr->u32ChnCnt)
        {
            bFound = TRUE;
            break;
        }
    }

    return bFound;
}

MI_S32 MI_AI_IMPL_SetPubAttr(MI_AUDIO_DEV AiDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(3743, AiDevId);
    MI_AI_CHECK_POINTER(3744, pstAttr);

    if (TRUE == _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(3748, "Dev%d has been enable!!!\n", AiDevId);
        return MI_AI_ERR_NOT_SUPPORT;
    }

    if (2 == AiDevId)
    {
        if (E_MI_AUDIO_MODE_I2S_MASTER != pstAttr->eWorkmode)
        {
            DBG_ERR(3767, "This chip only supports I2s master.\n");
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
    }

    if ((4 == AiDevId) || (5 == AiDevId))
    {
        if (E_MI_AUDIO_MODE_I2S_MASTER != pstAttr->eWorkmode)
        {
            DBG_ERR(3777, "This chip only supports I2s master.\n");
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
    }

    if (FALSE == _MI_AI_CheckChannelCount(AiDevId, pstAttr))
    {
        DBG_ERR(3785, "Invalid channel count!!!\n");
        if ((0 == AiDevId) || (3 == AiDevId))
        {
            if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAttr->eSoundmode) || (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAttr->eSoundmode))
            {
                DBG_ERR(3792, "Amic/LineIn Mono/Queue mode only supports 1 or 2 channel(s)!!!\n");
            }
            else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAttr->eSoundmode)
            {
                DBG_ERR(3796, "Amic/LineIn Stereo mode only supports 1 channel!!!\n");
            }
        }
        else if (1 == AiDevId)
        {
            if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAttr->eSoundmode) || (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAttr->eSoundmode))
            {
                DBG_ERR(3808, "Dmic Mono/Queue mode only supports 1, 2 or 4 channel(s)!!!\n");
            }
            else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAttr->eSoundmode)
            {
                DBG_ERR(3812, "Dmic Stereo mode only supports 1 or 2 channel(s)!!!\n");
            }
        }
        else if (2 == AiDevId)
        {
            if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAttr->eSoundmode) || (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAttr->eSoundmode))
            {
                if ((E_MI_AUDIO_MODE_I2S_MASTER == pstAttr->eWorkmode) || (E_MI_AUDIO_MODE_I2S_SLAVE == pstAttr->eWorkmode))
                {
                    DBG_ERR(3823, "Mono/Queue mode: Normal I2S only supports 2 channels!!!\n");
                }
            }
            else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAttr->eSoundmode)
            {
                if ((E_MI_AUDIO_MODE_I2S_MASTER == pstAttr->eWorkmode) || (E_MI_AUDIO_MODE_I2S_SLAVE == pstAttr->eWorkmode))
                {
                    DBG_ERR(3838, "Stereo mode: Normal I2S only supports 1 channel!!!\n");
                }
            }
        }
        else if (4 == AiDevId)
        {
            if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAttr->eSoundmode) || (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAttr->eSoundmode))
            {
                DBG_ERR(3855, "AmicAndI2sRx Mono/Queue mode only supports 4 channel(s)!!!\n");
            }
            else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAttr->eSoundmode)
            {
                DBG_ERR(3859, "AmicAndI2sRx Stereo mode only supports 2 channel(S)!!!\n");
            }
        }
        else if (5 == AiDevId)
        {
            if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAttr->eSoundmode) || (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAttr->eSoundmode))
            {
                DBG_ERR(3867, "DmicAndI2sRx Mono/Queue mode only supports 4 channel(s)!!!\n");
            }
            else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAttr->eSoundmode)
            {
                DBG_ERR(3871, "DmicAndI2sRx Stereo mode only supports 2 channel(S)!!!\n");
            }
        }
        return MI_AI_ERR_ILLEGAL_PARAM;
    }

    _gastAiDevInfo[AiDevId].AiDevId     = AiDevId;
    _gastAiDevInfo[AiDevId].bDevAttrSet = TRUE;
    memcpy(&_gastAiDevInfo[AiDevId].stDevAttr, pstAttr, sizeof(MI_AUDIO_Attr_t));
    _MI_AI_IMPL_DropLostExtAecChn(&_gastAiDevInfo[AiDevId], pstAttr->u32ChnCnt);

    return s32Ret;
}

MI_S32 MI_AI_IMPL_GetPubAttr(MI_AUDIO_DEV AiDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(3899, AiDevId);
    MI_AI_CHECK_POINTER(3900, pstAttr);

    memcpy(pstAttr, &_gastAiDevInfo[AiDevId].stDevAttr, sizeof(MI_AUDIO_Attr_t));

    return s32Ret;
}

MI_S32 MI_AI_IMPL_Enable(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnIdx;

    MI_AI_CHECK_DEVID(3921, AiDevId);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevAttrSet)
    {
        DBG_ERR(3926, "Dev%d has not be set pub attribute.\n", AiDevId);
        return MI_AI_ERR_NOT_CONFIG;
    }

    if (TRUE == _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(3933, "Dev%d has been enabled.\n", AiDevId);
        return MI_SUCCESS;
    }

    _MI_AI_IMPL_InitTimer(AiDevId);

    s32Ret = _MI_AI_IMPL_AllocTmpBuffer(AiDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3949, "Dev%d alloc tmp buffer error!!!\n", AiDevId);
        goto DEINIT_TIMER;
    }

    s32Ret = _MI_AI_IMPL_AllocDmaBuffer(AiDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3957, "Dev%d alloc Dma Buffer error.\n", AiDevId);
        goto FREE_TMP_BUF;
    }

    s32Ret = _MI_AI_IMPL_InitMhal(AiDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3965, "Dev%d init mhal error!!!\n", AiDevId);
        goto FREE_DMA_BUF;
    }

    s32Ret = _MI_AI_CreateDevice(AiDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3973, "Create Dev:%d failed\n", AiDevId);
        goto DEINIT_MHAL;
    }

    _gastAiDevInfo[AiDevId].u32CurProcessChn = 0;
    _gastAiDevInfo[AiDevId].bInitAiPts       = FALSE;
    _gastAiDevInfo[AiDevId].bDevEnable       = TRUE;
    for (u32ChnIdx = 0; u32ChnIdx < _gastAiDevInfo[AiDevId].stDevAttr.u32ChnCnt; u32ChnIdx++)
    {
        _gastAiDevInfo[AiDevId].astChanInfo[u32ChnIdx].u64BufIndex = 0;
    }

    DBG_INFO(3986, "MI_AI IMPL Enable success. \n");
    return MI_SUCCESS;

DEINIT_MHAL:
    s32Ret = _MI_AI_IMPL_DeinitMhal(AiDevId, FALSE);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3992, "Dev%d deinit mhal error!!!\n", AiDevId);
    }

FREE_DMA_BUF:
    s32Ret = _MI_AI_IMPL_FreeDmaBuffer(AiDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3998, "Dev%d free dma buffer error!!!\n", AiDevId);
    }

FREE_TMP_BUF:
    s32Ret = _MI_AI_IMPL_FreeTmpBuffer(AiDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4004, "Dev%d free tmp buffer error!!!\n", AiDevId);
    }

DEINIT_TIMER:
    _MI_AI_IMPL_DeinitTimer(AiDevId);
    s32Ret = MI_AI_ERR_BUSY;

    return s32Ret;
}

MI_S32 MI_AI_IMPL_Disable(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32FreeRet;
    MI_S32 s32ChanlIdx;
    MI_U32 u32ChnIdx;

    MI_AI_CHECK_DEVID(4040, AiDevId);

    if (FALSE == _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(4044, "Dev%d has been disabled.\n", AiDevId);
        return MI_SUCCESS;
    }

    for (s32ChanlIdx = 0; s32ChanlIdx < MI_AI_MAX_CHN_NUM; s32ChanlIdx++)
    {
        if (TRUE == _gastAiDevInfo[AiDevId].astChanInfo[s32ChanlIdx].bChanEnable)
        {
            DBG_ERR(4052, "Dev%d Chn%d is enable.\n", AiDevId, s32ChanlIdx);
            return MI_AI_ERR_BUSY;
        }
    }

    /* First everything that uses the buffers and the device handle, then the buffers. */
    _MI_AI_IMPL_DeinitTimer(AiDevId);

    CamOsMutexLock(&_gastAiDevInfo[AiDevId].stMhalLock);
    s32Ret = _MI_AI_IMPL_DeinitMhal(AiDevId, TRUE);
    if (MI_SUCCESS == s32Ret)
    {
        _gastAiDevInfo[AiDevId].bInitStartPcmIn = FALSE;
    }
    else
    {
        DBG_ERR(4066, "Dev%d deinit mhal error.\n", AiDevId);
    }
    CamOsMutexUnlock(&_gastAiDevInfo[AiDevId].stMhalLock);

    s32Ret = _MI_AI_DestroyDevice(AiDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4113, "Dev%d destroy device error!!!\n", AiDevId);
    }

    mutex_lock(&ai_dump_lock);
    if (_gastAiDumpInfo[AiDevId].bDumpEnable)
    {
        _MI_AI_CloseDumpFiles(_gastAiDumpInfo[AiDevId].astFile);
        _gastAiDumpInfo[AiDevId].u32Count     = 0;
        _gastAiDumpInfo[AiDevId].u32TotalSize = 0;
        _gastAiDumpInfo[AiDevId].bDumpEnable  = FALSE;
    }
    if (_gastAiDumpMhalChnInfo[AiDevId].bDumpMhalChnEnable)
    {
        _MI_AI_CloseDumpFiles(_gastAiDumpMhalChnInfo[AiDevId].astFile);
        _gastAiDumpMhalChnInfo[AiDevId].bDumpMhalChnEnable = FALSE;
    }
    mutex_unlock(&ai_dump_lock);

    s32FreeRet = _MI_AI_IMPL_FreeDmaBuffer(AiDevId);
    if (MI_SUCCESS != s32FreeRet)
    {
        DBG_ERR(4074, "Dev%d free dma buffer error.\n", AiDevId);
    }

    s32FreeRet = _MI_AI_IMPL_FreeTmpBuffer(AiDevId);
    if (MI_SUCCESS != s32FreeRet)
    {
        DBG_ERR(4081, "Dev%d free tmp buffer error.\n", AiDevId);
    }

    _gastAiDevInfo[AiDevId].bDevEnable      = FALSE;
    _gastAiDevInfo[AiDevId].bInitAiPts      = FALSE;
    _gastAiDevInfo[AiDevId].u64AiHwStartPts = 0;
    for (u32ChnIdx = 0; u32ChnIdx < _gastAiDevInfo[AiDevId].stDevAttr.u32ChnCnt; u32ChnIdx++)
    {
        _gastAiDevInfo[AiDevId].astChanInfo[u32ChnIdx].u64BufIndex = 0;
    }

    return s32Ret;
}

MI_S32 MI_AI_IMPL_EnableChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(4145, AiDevId);
    MI_AI_CHECK_CHNID(4146, AiDevId, AiChn);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(4151, "Dev%d has not been enabled.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE == _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(4157, "Dev%d Chn%d has been enabled.\n", AiDevId, AiChn);
        return MI_SUCCESS;
    }

    s32Ret = mi_sys_EnableChannel(_gastAiDevInfo[AiDevId].hDevSysHandle, AiChn);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4165, "Dev%d Chn%d enable channel error.\n", AiDevId, AiChn);
        return s32Ret;
    }

    s32Ret = mi_sys_EnableOutputPort(_gastAiDevInfo[AiDevId].hDevSysHandle, AiChn, 0, 0);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4172, "MI AI device %d fail to enable output port.\n", AiDevId);
        return s32Ret;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable        = TRUE;
    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bPortEnable        = TRUE;
    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].s32ChnId           = AiChn;
    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].s32OutputPortId    = 0;
    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].u32ReadTotalFrmCnt = 0;
    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].u64BufIndex        = 0;

    DBG_INFO(4262, "MI_AI Enable chn success. \n");
    return s32Ret;
}

MI_S32 MI_AI_IMPL_DisableChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(4283, AiDevId);
    MI_AI_CHECK_CHNID(4284, AiDevId, AiChn);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(4288, "Dev%d has not been enabled.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (FALSE == _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(4294, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        return MI_SUCCESS;
    }

    s32Ret = mi_sys_DisableChannel(_gastAiDevInfo[AiDevId].hDevSysHandle, AiChn);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4301, "Dev%d Chn%d disable channel error.\n", AiDevId, AiChn);
        return s32Ret;
    }

    s32Ret = mi_sys_DisableOutputPort(_gastAiDevInfo[AiDevId].hDevSysHandle, AiChn, 0, 0);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4308, "Dev%d Chn%d disable output port error.\n", AiDevId, AiChn);
        return s32Ret;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable = FALSE;
    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bPortEnable = FALSE;
    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].u64BufIndex = 0;

    return s32Ret;
}

MI_S32 MI_AI_IMPL_SetChnParam(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bEnableGainSetting;
    MI_U32 u32ChnIdx, u32ChnStart, u32ChnEnd;

    MI_AI_CHECK_DEVID(4366, AiDevId);
    MI_AI_CHECK_CHNID(4367, AiDevId, AiChn);
    MI_AI_CHECK_POINTER(4368, pstChnParam);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(4372, "Dev%d has not been enabled.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if ((4 == AiDevId) || (5 == AiDevId))
    {
        if ((E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
            || (E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode))
        {
            if ((2 == AiChn) || (3 == AiChn))
            {
                DBG_ERR(4386, "This Dev[%d] dose not support set this channel[%d].\n", AiDevId, AiChn);
                return MI_AI_ERR_NOT_SUPPORT;
            }
        }
        else if (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
        {
            if (1 == AiChn)
            {
                DBG_ERR(4395, "This Dev[%d] dose not support set this channel[%d].\n", AiDevId, AiChn);
                return MI_AI_ERR_NOT_SUPPORT;
            }
        }
    }

    if (1 == AiDevId)
    {
        if ((pstChnParam->stChnGain.s16FrontGain < 0) || (pstChnParam->stChnGain.s16FrontGain > 4))
        {
            DBG_ERR(4418, "Dmic Front Gain only support 0~4!!!\n");
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
    }

    if ((E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
        || (E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode))
    {
        u32ChnStart = AiChn;
        u32ChnEnd   = AiChn + 1;
    }
    else if (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
    {
        u32ChnStart = AiChn * 2;
        u32ChnEnd   = AiChn * 2 + 2;
    }
    else
    {
        u32ChnStart = 0;
        u32ChnEnd   = 0;
    }

    bEnableGainSetting = pstChnParam->stChnGain.bEnableGainSet;
    for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
    {
        if (TRUE == bEnableGainSetting)
        {
            if ((0 == AiDevId) || (4 == AiDevId))
            {
                s32Ret = MHAL_AUDIO_SetAdcGain(AiDevId, pstChnParam->stChnGain.s16FrontGain, u32ChnIdx);
            }
            else if ((1 == AiDevId) || (5 == AiDevId))
            {
                s32Ret = MHAL_AUDIO_SetDmicGain(AiDevId, pstChnParam->stChnGain.s16FrontGain, u32ChnIdx);
            }
            else if (3 == AiDevId)
            {
                s32Ret = MHAL_AUDIO_SetAdcGain(AiDevId, pstChnParam->stChnGain.s16FrontGain, u32ChnIdx);
            }

            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(4467, "Failure to set front gain!!!\n");
                return MI_AI_ERR_BUSY;
            }
            else
            {
                DBG_INFO(4472, "Dev%dChn%d set front gain(%d) success!!!\n", AiDevId, u32ChnIdx, pstChnParam->stChnGain.s16FrontGain);
            }

            if ((0 == AiDevId) || (3 == AiDevId) || (4 == AiDevId))
            {
                s32Ret = MHAL_AUDIO_SetGainIn(AiDevId, pstChnParam->stChnGain.s16RearGain, u32ChnIdx);
                if (MI_SUCCESS != s32Ret)
                {
                    DBG_ERR(4486, "Failure to set rear gain!!!\n");
                    return MI_AI_ERR_BUSY;
                }
                else
                {
                    DBG_INFO(4491, "Dev%dChn%d set rear gain(%d) success!!!\n", AiDevId, u32ChnIdx, pstChnParam->stChnGain.s16RearGain);
                }
            }
        }
    }

    if (bEnableGainSetting)
    {
        _gastAiDevInfo[AiDevId].astChanInfo[u32ChnStart].stChnParam.stChnGain.bEnableGainSet = pstChnParam->stChnGain.bEnableGainSet;
        _gastAiDevInfo[AiDevId].astChanInfo[u32ChnStart].stChnParam.stChnGain.s16FrontGain   = pstChnParam->stChnGain.s16FrontGain;
        _gastAiDevInfo[AiDevId].astChanInfo[u32ChnStart].stChnParam.stChnGain.s16RearGain    = pstChnParam->stChnGain.s16RearGain;
    }

    return s32Ret;
}

MI_S32 MI_AI_IMPL_GetChnParam(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnIdx;

    MI_AI_CHECK_DEVID(4527, AiDevId);
    MI_AI_CHECK_CHNID(4528, AiDevId, AiChn);
    MI_AI_CHECK_POINTER(4529, pstChnParam);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(4533, "Dev%d has not been enabled.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if ((E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
        || (E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode))
    {
        u32ChnIdx = AiChn;
    }
    else if (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
    {
        u32ChnIdx = AiChn * 2;
    }
    else
    {
        u32ChnIdx = 0;
    }

    memcpy(pstChnParam, &_gastAiDevInfo[AiDevId].astChanInfo[u32ChnIdx].stChnParam, sizeof(MI_AI_ChnParam_t));

    return s32Ret;
}

MI_S32 MI_AI_IMPL_ClrPubAttr(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(4565, AiDevId);

    if (_gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(4570, "Dev%d has been enable.\n", AiDevId);
        return MI_AI_ERR_BUSY;
    }

    _gastAiDevInfo[AiDevId].bDevAttrSet = FALSE;
    memset(&_gastAiDevInfo[AiDevId].stDevAttr, 0, sizeof(MI_AUDIO_Attr_t));

    return s32Ret;
}

MI_S32 MI_AI_IMPL_SetVqeVolume(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 s32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnIdx, u32ChnStart, u32ChnEnd;

    MI_AI_CHECK_DEVID(4585, AiDevId);
    MI_AI_CHECK_CHNID(4586, AiDevId, AiChn);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(4590, "Dev%d has not been enable.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if ((4 == AiDevId) || (5 == AiDevId))
    {
        if ((E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
            || (E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode))
        {
            if ((2 == AiChn) || (3 == AiChn))
            {
                DBG_ERR(4604, "This Dev[%d] does not support set Chn[%d].\n", AiDevId, AiChn);
                return MI_AI_ERR_NOT_SUPPORT;
            }
        }
        else if (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
        {
            if (1 == AiChn)
            {
                DBG_ERR(4613, "This Dev[%d] does not support set Chn[%d].\n", AiDevId, AiChn);
                return MI_AI_ERR_NOT_SUPPORT;
            }
        }
    }

    if ((((0 == AiDevId) || (4 == AiDevId)) && ((s32VolumeDb < 0) || (s32VolumeDb > 21)))
        || ((3 == AiDevId) && ((s32VolumeDb < 0) || (s32VolumeDb > 7)))
        || (((1 == AiDevId) || (5 == AiDevId)) && ((s32VolumeDb < 0) || (s32VolumeDb > 4))))
    {
        DBG_ERR(4643, "s32VolumeDb is out of range!!!\n Amic [0, 21], Line in [0, 9],Dmic [0, 4].\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }

    if ((E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
        || (E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode))
    {
        u32ChnStart = AiChn;
        u32ChnEnd   = AiChn + 1;
    }
    else if (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
    {
        u32ChnStart = AiChn * 2;
        u32ChnEnd   = AiChn * 2 + 2;
    }
    else
    {
        u32ChnStart = 0;
        u32ChnEnd   = 0;
    }

    for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
    {
        if ((0 == AiDevId) || (3 == AiDevId) || (4 == AiDevId))
        {
            s32Ret = MHAL_AUDIO_SetAdcGain(AiDevId, s32VolumeDb, u32ChnIdx);
        }
        else if ((1 == AiDevId) || (5 == AiDevId))
        {
            s32Ret = MHAL_AUDIO_SetDmicGain(AiDevId, s32VolumeDb, u32ChnIdx);
        }

        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(4680, "Failure to set gain!!!\n");
            return MI_AI_ERR_BUSY;
        }
        else
        {
            DBG_INFO(4685, "Dev%dChn%d set gain(%d) success!!!\n", AiDevId, u32ChnIdx, s32VolumeDb);
        }
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].stChnParam.stChnGain.s16FrontGain = s32VolumeDb;

    return s32Ret;
}

MI_S32 MI_AI_IMPL_SetExtAecChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_CHN AiAECSndChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(4698, AiDevId);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(4703, "Dev%d has not been enable.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    MI_AI_CHECK_CHNID(4706, AiDevId, AiChn);
    MI_AI_CHECK_CHNID(4707, AiDevId, AiAECSndChn);

    if (_gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(4709, "Dev%d Chn%d is enable, not support Ext Aec!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].stAiExtAecAttr.bEnableExtAec = TRUE;
    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].stAiExtAecAttr.AiAecSndChn   = AiAECSndChn;
    _gastAiDevInfo[AiDevId].astChanInfo[AiAECSndChn].bExtAecSndChn          = TRUE;

    return s32Ret;
}

MI_S32 MI_AI_IMPL_GetChipDevNum(MI_U8 *pu8ChipDevNum)
{
    *pu8ChipDevNum = MI_AI_MAX_DEV_NUM;
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_MuteChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_BOOL bMute)
{
    MI_AI_CHECK_DEVID(4725, AiDevId);
    if (AiChn < 0 || AiChn >= MI_AI_MAX_CHN_NUM)
    {
        DBG_ERR(4726, "Aichn is invalid! Aichn = %u.\n", AiChn);
        return MI_AI_ERR_INVALID_CHNID;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bMute = bMute;
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_EnableReSmp(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_SampleRate_e eOutSampleRate)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(4748, AiDevId);
    MI_AI_CHECK_CHNID(4749, AiDevId, AiChn);
    MI_AI_CHECK_SAMPLERATE(4750, eOutSampleRate);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(4754, "Dev%d has not been enabled.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(4760, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE == _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bResampleEnable)
    {
        DBG_ERR(4766, "Dev%d Chn%d has been enable resample!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_SUPPORT;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bResampleEnable = TRUE;
    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].eOutResampleRate = eOutSampleRate;

    return s32Ret;
}

MI_S32 MI_AI_IMPL_DisableReSmp(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(4791, AiDevId);
    MI_AI_CHECK_CHNID(4792, AiDevId, AiChn);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(4796, "Dev%d has not been enabled.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(4802, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (FALSE == _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bResampleEnable)
    {
        DBG_ERR(4808, "Dev%d Chn%d has been disable resample!!!\n", AiDevId, AiChn);
        return MI_SUCCESS;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bResampleEnable = FALSE;

    return s32Ret;
}

MI_S32 MI_AI_IMPL_SetVqeAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AI_VqeConfig_t *pstVqeConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(4842, AiDevId);
    MI_AI_CHECK_CHNID(4843, AiDevId, AiChn);
    MI_AI_CHECK_POINTER(4844, pstVqeConfig);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(4849, "Dev%d has not been enabled.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(4855, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_ENABLED;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bVqeAttrSet = TRUE;
    memcpy(&_gastAiDevInfo[AiDevId].astChanInfo[AiChn].stAiVqeConfig, pstVqeConfig, sizeof(MI_AI_VqeConfig_t));

    return s32Ret;
}

MI_S32 MI_AI_IMPL_EnableVqe(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(4878, AiDevId);
    MI_AI_CHECK_CHNID(4879, AiDevId, AiChn);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(4884, "Dev%d has not been enabled.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(4890, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bVqeAttrSet)
    {
        DBG_ERR(4896, "Dev%d Chn%d has not been set vqe attribute.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_PERM;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bVqeEnable)
    {
        _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bVqeEnable = TRUE;
    }

    return s32Ret;
}

MI_S32 MI_AI_IMPL_DisableVqe(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(4922, AiDevId);
    MI_AI_CHECK_CHNID(4923, AiDevId, AiChn);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(4927, "Dev%d has not been enabled.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(4933, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bVqeAttrSet)
    {
        DBG_ERR(4939, "Dev%d Chn%d has not been set vqe attribute.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_PERM;
    }

    if (FALSE == _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bVqeEnable)
    {
        DBG_ERR(4945, "Dev%d Chn%d has been disabled vqe.\n", AiDevId, AiChn);
        return MI_SUCCESS;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bVqeEnable = FALSE;

    return s32Ret;
}

MI_S32 MI_AI_IMPL_SetAencAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AencConfig_t *pstAencConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(4961, AiDevId);
    MI_AI_CHECK_CHNID(4962, AiDevId, AiChn);
    MI_AI_CHECK_POINTER(4963, pstAencConfig);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(4968, "Dev%d has not been set enable.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(4974, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (_gastAiDevInfo[AiDevId].astChanInfo[AiChn].bAencEnable)
    {
        DBG_ERR(4980, "Dev%d Chn%d has been enabled aenc.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_PERM;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bAencAttrSet = TRUE;
    memcpy(&_gastAiDevInfo[AiDevId].astChanInfo[AiChn].stAiAencConfig, pstAencConfig, sizeof(MI_AI_AencConfig_t));

    return s32Ret;
}

MI_S32 MI_AI_IMPL_EnableAenc(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(4996, AiDevId);
    MI_AI_CHECK_CHNID(4997, AiDevId, AiChn);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(5001, "Dev%d has not been enable.\n", AiDevId);
        return MI_AI_ERR_BUSY;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(5007, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bAencAttrSet)
    {
        DBG_ERR(5013, "Dev%d Chn%d has not been set aenc attribute.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_PERM;
    }

    if (TRUE == _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bAencEnable)
    {
        DBG_ERR(5019, "Dev%d Chn%d has been enabled aenc.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_SUPPORT;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bAencEnable = TRUE;

    return s32Ret;
}

MI_S32 MI_AI_IMPL_DisableAenc(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(5033, AiDevId);
    MI_AI_CHECK_CHNID(5034, AiDevId, AiChn);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(5038, "Dev%d has not been enable.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(5044, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bAencAttrSet)
    {
        DBG_ERR(5050, "Dev%d Chn%d has not been set aenc attribute.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_PERM;
    }

    if (FALSE == _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bAencEnable)
    {
        DBG_ERR(5056, "Dev%d Chn%d has not been enabled aenc.\n", AiDevId, AiChn);
        return MI_SUCCESS;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bAencEnable = FALSE;

    return s32Ret;
}

MI_S32 MI_AI_IMPL_SetAedAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AedConfig_t *pstAedConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(5084, AiDevId);
    MI_AI_CHECK_CHNID(5085, AiDevId, AiChn);
    MI_AI_CHECK_POINTER(5086, pstAedConfig);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(5092, "Dev%d has not been enable.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(5098, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (_gastAiDevInfo[AiDevId].astChanInfo[AiChn].bAedEnable)
    {
        DBG_ERR(5104, "Dev%d Chn%d has been enabled aed.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_PERM;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bAedAttrSet = TRUE;
    memcpy(&_gastAiDevInfo[AiDevId].astChanInfo[AiChn].stAiAedConfig, pstAedConfig, sizeof(MI_AI_AedConfig_t));

    return s32Ret;
}

MI_S32 MI_AI_IMPL_EnableAed(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(5129, AiDevId);
    MI_AI_CHECK_CHNID(5130, AiDevId, AiChn);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(5135, "Dev%d has not been enable.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(5141, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bAedAttrSet)
    {
        DBG_ERR(5147, "Dev%d Chn%d has not been set aed attribute.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_PERM;
    }

    if (TRUE == _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bAedEnable)
    {
        DBG_ERR(5153, "Dev%d Chn%d has been enabled aed.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_SUPPORT;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bAedEnable = TRUE;

    return s32Ret;
}

MI_S32 MI_AI_IMPL_DisableAed(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(5175, AiDevId);
    MI_AI_CHECK_CHNID(5176, AiDevId, AiChn);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(5180, "Dev%d has not been enable.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(5186, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bAedAttrSet)
    {
        DBG_ERR(5192, "Dev%d Chn%d has not been set aed attribute.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_PERM;
    }

    if (FALSE == _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bAedEnable)
    {
        DBG_ERR(5198, "Dev%d Chn%d has been disabled aed.\n", AiDevId, AiChn);
        return MI_SUCCESS;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bAedEnable = FALSE;

    return s32Ret;
}

MI_S32 MI_AI_IMPL_SetSslInitAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_SslInitAttr_t *pstSslInitAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(5227, AiDevId);
    MI_AI_CHECK_CHNID(5228, AiDevId, AiChn);
    MI_AI_CHECK_POINTER(5229, pstSslInitAttr);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(5234, "Dev%d has not been enable.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(5240, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (_gastAiDevInfo[AiDevId].astChanInfo[AiChn].bSslEnable)
    {
        DBG_ERR(5246, "Dev%d Chn%d has been enabled ssl.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_PERM;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bSslInitAttrSet = TRUE;
    memcpy(&_gastAiDevInfo[AiDevId].astChanInfo[AiChn].stAiSslInitAttr, pstSslInitAttr, sizeof(MI_AI_SslInitAttr_t));

    return s32Ret;
}

MI_S32 MI_AI_IMPL_SetSslConfigAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_SslConfigAttr_t *pstSslConfigAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(5277, AiDevId);
    MI_AI_CHECK_CHNID(5278, AiDevId, AiChn);
    MI_AI_CHECK_POINTER(5279, pstSslConfigAttr);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(5284, "Dev%d has not been enable.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(5290, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_ENABLED;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bSslConfigAttrSet = TRUE;
    memcpy(&_gastAiDevInfo[AiDevId].astChanInfo[AiChn].stAiSslConfigAttr, pstSslConfigAttr, sizeof(MI_AI_SslConfigAttr_t));

    return s32Ret;
}

MI_S32 MI_AI_IMPL_EnableSsl(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(5314, AiDevId);
    MI_AI_CHECK_CHNID(5315, AiDevId, AiChn);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(5320, "Dev%d has not been enable.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(5326, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bSslInitAttrSet)
    {
        DBG_ERR(5332, "Dev%d Chn%d has not been set ssl init attribute.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_PERM;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bSslConfigAttrSet)
    {
        DBG_ERR(5338, "Dev%d Chn%d has not been set ssl config attribute.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_PERM;
    }

    if (TRUE == _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bSslEnable)
    {
        DBG_ERR(5344, "Dev%d Chn%d has been enabled ssl.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_SUPPORT;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bSslEnable = TRUE;

    return s32Ret;
}

MI_S32 MI_AI_IMPL_DisableSsl(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(5366, AiDevId);
    MI_AI_CHECK_CHNID(5367, AiDevId, AiChn);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(5371, "Dev%d has not been enable.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(5377, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (FALSE == _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bSslEnable)
    {
        DBG_ERR(5383, "Dev%d Chn%d has been disabled Ssl.\n", AiDevId, AiChn);
        return MI_SUCCESS;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bSslEnable = FALSE;
    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bSslInitAttrSet = FALSE;
    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bSslConfigAttrSet = FALSE;

    return s32Ret;
}

MI_S32 MI_AI_IMPL_SetBfInitAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_BfInitAttr_t *pstBfInitAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(5414, AiDevId);
    MI_AI_CHECK_CHNID(5415, AiDevId, AiChn);
    MI_AI_CHECK_POINTER(5416, pstBfInitAttr);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(5421, "Dev%d has not been enable.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(5427, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (_gastAiDevInfo[AiDevId].astChanInfo[AiChn].bBfEnable)
    {
        DBG_ERR(5433, "Dev%d Chn%d has been enabled bf.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_PERM;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bBfInitAttrSet = TRUE;
    memcpy(&_gastAiDevInfo[AiDevId].astChanInfo[AiChn].stAiBfInitAttr, pstBfInitAttr, sizeof(MI_AI_BfInitAttr_t));

    return s32Ret;
}

MI_S32 MI_AI_IMPL_SetBfConfigAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_BfConfigAttr_t *pstBfConfigAttr, MI_U8 u8Den, MI_U8 u8Num)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(5466, AiDevId);
    MI_AI_CHECK_CHNID(5467, AiDevId, AiChn);
    MI_AI_CHECK_POINTER(5468, pstBfConfigAttr);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(5473, "Dev%d has not been enable.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(5479, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_ENABLED;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bBfConfigAttrSet = TRUE;
    memcpy(&_gastAiDevInfo[AiDevId].astChanInfo[AiChn].stAiBfConfigAttr, pstBfConfigAttr, sizeof(MI_AI_BfConfigAttr_t));
    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].u8BfOutputGainDen = u8Den;
    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].u8BfOutputGainNum = u8Num;

    return s32Ret;
}

MI_S32 MI_AI_IMPL_EnableBf(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(5505, AiDevId);
    MI_AI_CHECK_CHNID(5506, AiDevId, AiChn);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(5511, "Dev%d has not been enable.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(5517, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bBfInitAttrSet)
    {
        DBG_ERR(5523, "Dev%d Chn%d has not been set bf init attribute.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_PERM;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bBfConfigAttrSet)
    {
        DBG_ERR(5529, "Dev%d Chn%d has not been set bf config attribute.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_PERM;
    }

    if (TRUE == _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bBfEnable)
    {
        DBG_ERR(5535, "Dev%d Chn%d has been enabled bf.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_SUPPORT;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bBfEnable = TRUE;

    return s32Ret;
}

MI_S32 MI_AI_IMPL_DisableBf(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(5557, AiDevId);
    MI_AI_CHECK_CHNID(5558, AiDevId, AiChn);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(5562, "Dev%d has not been enable.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(5568, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (FALSE == _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bBfEnable)
    {
        DBG_ERR(5574, "Dev%d Chn%d has been disabled Bf.\n", AiDevId, AiChn);
        return MI_SUCCESS;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bBfEnable = FALSE;
    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bBfInitAttrSet = FALSE;
    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bBfConfigAttrSet = FALSE;
    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].s32BfDoa = 0;
    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bSetBfDoa = FALSE;

    return s32Ret;
}

MI_S32 MI_AI_IMPL_SetBfDoa(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 s32BfDoa)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AI_CHECK_DEVID(5602, AiDevId);
    MI_AI_CHECK_CHNID(5603, AiDevId, AiChn);

    if ((s32BfDoa < -180) || (s32BfDoa > 180))
    {
        DBG_ERR(5607, "s32BfDoa[%d] only supports 0~180 currently.\n", s32BfDoa);
        return MI_AI_ERR_NOT_SUPPORT;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(5614, "Dev%d has not been enable.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(5620, "Dev%d Chn%d has not been enable.\n", AiDevId, AiChn);
        return MI_AI_ERR_NOT_ENABLED;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bSetBfDoa = TRUE;
    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].s32BfDoa  = s32BfDoa;

    return s32Ret;
}
