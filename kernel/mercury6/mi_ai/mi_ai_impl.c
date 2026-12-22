#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/fs.h>
#include <linux/err.h>
#include <linux/uaccess.h>

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_sys_internal.h"
#include "mi_sys_debug.h"
#include "mi_syscfg_datatype.h"
#include "mi_syscfg.h"
#include "mhal_audio.h"
#include "mi_ai_datatype_internal.h"
#include "mi_ai_impl.h"

#define MI_AI_CHECK_DEVID(line, AiDevId)                                                                                 \
    if ((AiDevId) < 0 || (AiDevId) >= MI_AI_MAX_DEV_NUM)                                                                 \
    {                                                                                                                    \
        DBG_ERR(line, "[%s:%d] invalid device id[%d], support device id[0, %d].\n", __func__, line, AiDevId,             \
                MI_AI_MAX_DEV_NUM - 1);                                                                                  \
        return MI_AI_ERR_INVALID_DEVID;                                                                                  \
    }

#define MI_AI_CHECK_CHNID(line, AiDevId, AiChn)                                                                          \
    if (0 == _gastAiDevInfo[AiDevId].stDevAttr.u32ChnCnt)                                                                \
    {                                                                                                                    \
        DBG_ERR(line, "[%s:%d] device[%d] has not set device attr.\n", __func__, line, AiDevId);                         \
        return MI_AI_ERR_INVALID_CHNID;                                                                                  \
    }                                                                                                                    \
    if ((AiChn) < 0 || (AiChn) >= _gastAiDevInfo[AiDevId].stDevAttr.u32ChnCnt)                                           \
    {                                                                                                                    \
        DBG_ERR(line, "[%s:%d] invalid channel id[%d], support device id[0, %d].\n", __func__, line, AiChn,              \
                _gastAiDevInfo[AiDevId].stDevAttr.u32ChnCnt - 1);                                                        \
        return MI_AI_ERR_INVALID_CHNID;                                                                                  \
    }

#define MI_AI_CHECK_POINTER(line, ptr)                                                                                   \
    if (NULL == (ptr))                                                                                                   \
    {                                                                                                                    \
        DBG_ERR(line, "[%s:%d] null pointer.\n", __func__, line);                                                        \
        return MI_AI_ERR_NULL_PTR;                                                                                       \
    }

#define MI_AI_CHECK_SAMPLERATE(line, eSamplerate)                                                                        \
    if ((E_MI_AUDIO_SAMPLE_RATE_8000 != (eSamplerate)) && (E_MI_AUDIO_SAMPLE_RATE_16000 != (eSamplerate))                \
        && (E_MI_AUDIO_SAMPLE_RATE_32000 != (eSamplerate)) && (E_MI_AUDIO_SAMPLE_RATE_48000 != (eSamplerate)))           \
    {                                                                                                                    \
        DBG_ERR(line, "[%s:%d] invalid sample rate[%d], only support 8/16/32/48K.\n", __func__, line, eSamplerate);      \
        return MI_AI_ERR_ILLEGAL_PARAM;                                                                                  \
    }

#define MI_AI_CHECK_BITWIDTH(line, eBitwidth)                                                                            \
    if (E_MI_AUDIO_BIT_WIDTH_16 != (eBitwidth))                                                                          \
    {                                                                                                                    \
        DBG_ERR(line, "[%s:%d] invalid bit width enum value[%d], only support 16bit.\n", __func__, line, eBitwidth);     \
        return MI_AI_ERR_ILLEGAL_PARAM;                                                                                  \
    }

#define MI_AI_TRANS_BITWIDTH_TO_BYTE(line, eBitwidth, u32Byte)                                                           \
    do                                                                                                                   \
    {                                                                                                                    \
        switch (eBitwidth)                                                                                               \
        {                                                                                                                \
            case E_MI_AUDIO_BIT_WIDTH_16:                                                                                \
                u32Byte = 2;                                                                                             \
                break;                                                                                                   \
            case E_MI_AUDIO_BIT_WIDTH_24:                                                                                \
                u32Byte = 4;                                                                                             \
                break;                                                                                                   \
            default:                                                                                                     \
                u32Byte = 0;                                                                                             \
                DBG_ERR(line, "[%s:%d] BitWidth is illegal = %u.\n", __func__, line, eBitwidth);                         \
                break;                                                                                                   \
        }                                                                                                                \
    } while (0)

int DmaBufferSize  = 0;
int ThreadPriority = 98;
module_param(DmaBufferSize, int, 0644);
module_param(ThreadPriority, int, 0644);

static CamOsAtomic_t stAiRefCount;

static _MI_AI_DevInfo_t *_gastAiDevInfo;

static _MI_AI_DumpPcmInfo_t     _gastAiDumpInfo[MI_AI_MAX_DEV_NUM];
static _MI_AI_DumpMhalChnInfo_t _gastAiDumpMhalChnInfo[MI_AI_MAX_DEV_NUM];

extern struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);

void _MI_AI_IMPL_InitGlobalData(void)
{
    if (NULL == _gastAiDevInfo)
    {
        _gastAiDevInfo = (_MI_AI_DevInfo_t *)CamOsMemAlloc(sizeof(_MI_AI_DevInfo_t) * MI_AI_MAX_DEV_NUM);
        BUG_ON(NULL == _gastAiDevInfo);
        memset(_gastAiDevInfo, 0, sizeof(_MI_AI_DevInfo_t) * MI_AI_MAX_DEV_NUM);
    }
}

static inline void _MI_AI_CHECK_XRUN(MI_U32 AiDevId)
{
    MI_S32 s32Ret;

    DBG_INFO(404, "Dev%d enter %s.\n", AiDevId, __func__);

    if (MHAL_AUDIO_IsPcmInXrun(AiDevId))
    {
        s32Ret = MHAL_AUDIO_StartPcmIn(AiDevId);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_WRN(411, "Dev%d MHAL_AUDIO_StartPcmIn error=%d!!!\n", AiDevId, s32Ret);
        }
        DBG_WRN(413, "Dev%d XRUN!!!\n", AiDevId);
    }

    DBG_INFO(416, "Dev%d exit %s.\n", AiDevId, __func__);
}

static MI_S32 _MI_AI_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32i;
    _MI_AI_DevInfo_t *pstAiDevInfo = (_MI_AI_DevInfo_t *)pUsrData;
    MI_BOOL bSyncClock;
    MI_U8 szDevName[30]     = "\0";
    MI_U8 szI2sWorkMode[15] = {0};
    MI_U8 szBitWidth[15]    = "\0";
    MI_U8 szSoundMode[15]   = "\0";
    MI_U8 szI2sFmt[15]      = "\0";
    MI_U8 szI2sMclk[15]     = {0};
    MI_U32 u32SampleRate       = pstAiDevInfo->stDevAttr.eSamplerate;
    MI_U32 u32PtNumPerFrm      = pstAiDevInfo->stDevAttr.u32PtNumPerFrm;
    MI_U32 u32WriteTotalFrmCnt = 0;
    MI_U32 u32ChnCnt           = pstAiDevInfo->stDevAttr.u32ChnCnt;
    MI_U32 u32TdmSlots;
    MI_U8 u8I2sBitWidth[15] = "\0";

    DBG_INFO(447, "Dev%d enter %s.\n", u32DevId, __func__);

    switch (u32DevId)
    {
        case 0:
            strcpy(szDevName, "ADC0/1");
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
            strcpy(szDevName, "ADC2/3");
            break;
        case 5:
            strcpy(szDevName, "ADC0/1/2/3");
            break;
        case 6:
            strcpy(szDevName, "Dmic(DMA2)");
            break;
        case 7:
            strcpy(szDevName, "I2sRx(DMA2)");
            break;
        case 8:
            strcpy(szDevName, "Amic+Dmic");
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
    else if (E_MI_AUDIO_BIT_WIDTH_32 == pstAiDevInfo->stDevAttr.eBitwidth)
    {
        strcpy(szBitWidth, "32bit");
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

    bSyncClock  = pstAiDevInfo->stDevAttr.WorkModeSetting.stI2sConfig.bSyncClock;
    u32TdmSlots = pstAiDevInfo->stDevAttr.WorkModeSetting.stI2sConfig.u32TdmSlots;

    switch (pstAiDevInfo->stDevAttr.WorkModeSetting.stI2sConfig.eI2sBitWidth)
    {
        case E_MI_AUDIO_BIT_WIDTH_16:
            strcpy(u8I2sBitWidth, "16bit");
            break;
        case E_MI_AUDIO_BIT_WIDTH_32:
            strcpy(u8I2sBitWidth, "32bit");
            break;
        default:
            strcpy(u8I2sBitWidth, "known");
            break;
    }

    handle.OnPrintOut(handle, "\n======================================Private AI%d Info ======================================\n\n",
                      u32DevId);
    handle.OnPrintOut(handle, "-----Start AI Dev%d Attr---------------------------------------------------------------\n\n",
                      u32DevId);
    handle.OnPrintOut(handle, "AiDev       SampR  BitWidth  SoundMod  PtNumPerFrm  TotalReadFrmCnt  ChnCnt\n");
    handle.OnPrintOut(handle, "%-10s  %-5d  %-8s  %-8s  %-11d  %-15d  %-6d\n\n", szDevName, u32SampleRate, szBitWidth, szSoundMode,
                      u32PtNumPerFrm, u32WriteTotalFrmCnt, u32ChnCnt);
    handle.OnPrintOut(handle, "I2sMode   I2sMclk   I2sFmt    bI2sSync   TdmSlots   I2sBitWidth\n");
    handle.OnPrintOut(handle, "%-8s  %-8s  %-8s  %-8d   %-8d   %-11s\n\n", szI2sWorkMode, szI2sMclk, szI2sFmt, bSyncClock, u32TdmSlots,
                      u8I2sBitWidth);
    handle.OnPrintOut(handle, "-----End AI Dev%d Attr---------------------------------------------------------------\n\n",
                      u32DevId);

    DBG_INFO(697, "Dev%d exit %s.\n", u32DevId, __func__);

    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    _MI_AI_DevInfo_t *pstAiDevInfo = (_MI_AI_DevInfo_t *)pUsrData;
    _MI_AI_ChanInfo_t *pstChanInfo;
    MI_AI_CHN AiChn;
    MI_U32 u32Iidx;
    MI_S32 s32FointGain, s32RearGain;
    MI_U8 szDevName[15] = "\0";
    MI_U32 u32ReadTotalFrmCnt;
    MI_BOOL bEnableChn;
    MI_U32 u32ChnCnt = pstAiDevInfo->stDevAttr.u32ChnCnt;
    MI_BOOL bMute;

    DBG_INFO(716, "Dev%d enter %s.\n", u32DevId, __func__);

    switch (u32DevId)
    {
        case 0:
            strcpy(szDevName, "ADC0/1");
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
            strcpy(szDevName, "ADC2/3");
            break;
        case 5:
            strcpy(szDevName, "ADC0/1/2/3");
            break;
        case 6:
            strcpy(szDevName, "Dmic(DMA2)");
            break;
        case 7:
            strcpy(szDevName, "I2sRx(DMA2)");
            break;
        case 8:
            strcpy(szDevName, "Amic+Dmic");
            break;
        default:
            strcpy(szDevName, "default");
            break;
    }

    for (u32Iidx = 0; u32Iidx < u32ChnCnt; u32Iidx++)
    {
        pstChanInfo = &pstAiDevInfo->astChanInfo[u32Iidx];
        MI_SYS_BUG_ON(825, NULL == pstChanInfo);
        AiChn              = pstChanInfo->s32ChnId;
        u32ReadTotalFrmCnt = pstChanInfo->u32ReadTotalFrmCnt;
        s32FointGain       = pstChanInfo->stChnParam.stChnGain.s16FrontGain;
        s32RearGain        = pstChanInfo->stChnParam.stChnGain.s16RearGain;
        bEnableChn         = pstChanInfo->bChanEnable;
        bMute              = pstChanInfo->bMute;

        handle.OnPrintOut(handle, "-----Start AI CHN%d STATUS------------------------------------------------------------\n\n",
                          AiChn);
        handle.OnPrintOut(handle, "AiDev       AiChn  bChnEnable  Volume      ReadFrmCnt  bMute\n");
        handle.OnPrintOut(handle, "%-10s  %-5d  %-10d  (%-4d,%-4d)  %-10d  %5d\n\n", szDevName, AiChn, bEnableChn, s32FointGain,
                          s32RearGain, u32ReadTotalFrmCnt, bMute);
        handle.OnPrintOut(handle, "-----End AI Chn%d STATUS-------------------------------------------------------------\n\n",
                          AiChn);
    }

    DBG_INFO(844, "Dev%d exit %s.\n", u32DevId, __func__);

    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(852, "Dev%d enter %s.\n", u32DevId, __func__);
    DBG_INFO(853, "Dev%d exit %s.\n", u32DevId, __func__);

    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_OnDumpOutputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(860, "Dev%d enter %s.\n", u32DevId, __func__);
    DBG_INFO(861, "Dev%d exit %s.\n", u32DevId, __func__);

    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(868, "Dev%d enter %s.\n", u32DevId, __func__);

    MI_SYS_BUG_ON(870, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "dump [Path] [ON/on/1, OFF/off/0];\t\tdump pcm data\n");
    handle.OnPrintOut(handle, "dump_mhal_chn [Path] [ON/on/1, OFF/off/0];\t\tdump pcm data\n");
    handle.OnPrintOut(handle, "set_ai_volume [ChnID] [Front Gain] [Rear Gain];\t\tSet AI volume");

    DBG_INFO(877, "Dev%d exit %s.\n", u32DevId, __func__);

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

    DBG_INFO(891, "Dev%d enter %s.\n", u32DevId, __func__);

    MI_SYS_BUG_ON(893, handle.OnPrintOut == NULL);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        handle.OnPrintOut(handle, "MI_AI Dev%d is disable.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (argc == 4)
    {
        u8ChnIndex   = CamOsStrtoul(argv[1], NULL, 10);
        s32FointGain = CamOsStrtol(argv[2], NULL, 10);
        s32RearGain  = CamOsStrtol(argv[3], NULL, 10);

        if ((0 == AiDevId) || (4 == AiDevId) || (5 == AiDevId))
        {
            if ((((0 == AiDevId) || (4 == AiDevId)) && (u8ChnIndex > 1)) || ((5 == AiDevId) && (u8ChnIndex > 3)))
            {
                if ((0 == AiDevId) || (4 == AiDevId))
                {
                    handle.OnPrintOut(handle, "Illegal Ai ChnID.Dev%d Only support[0,1].\n", AiDevId);
                }
                else
                {
                    handle.OnPrintOut(handle, "Illegal Ai ChnID.Dev%d Only support[0,3].\n", AiDevId);
                }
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
                handle.OnPrintOut(handle, "Dev%d Chn%d failed to call MHAL_AUDIO_SetAdcGain.\n", AiDevId, u8ChnIndex);
                return s32Ret;
            }
            pstAiDevInfo->astChanInfo[u8ChnIndex].stChnParam.stChnGain.s16FrontGain = s32FointGain;

            s32Ret = MHAL_AUDIO_SetGainIn(AiDevId, s32RearGain, u8ChnIndex);
            if (MI_SUCCESS != s32Ret)
            {
                handle.OnPrintOut(handle, "Dev%d Chn%d failed to call MHAL_AUDIO_SetGainIn.\n", AiDevId, u8ChnIndex);
                return s32Ret;
            }
            pstAiDevInfo->astChanInfo[u8ChnIndex].stChnParam.stChnGain.s16RearGain = s32RearGain;
        }
        else if ((1 == AiDevId) || (6 == AiDevId))
        {
            if (u8ChnIndex > 3)
            {
                handle.OnPrintOut(handle, "Illegal Ai ChnID.Dev%d Only support[0,1,2,3].\n", AiDevId);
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
                handle.OnPrintOut(handle, "Dev%d Chn%d failed to call MHAL_AUDIO_SetDmicGain.\n", AiDevId, u8ChnIndex);
                return s32Ret;
            }
            pstAiDevInfo->astChanInfo[u8ChnIndex].stChnParam.stChnGain.s16FrontGain = s32FointGain;
        }
        else if ((2 == AiDevId) || (7 == AiDevId))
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
                handle.OnPrintOut(handle, "Dev%d Chn%d failed to call MHAL_AUDIO_SetAdcGain.\n", AiDevId, u8ChnIndex);
                return s32Ret;
            }
            pstAiDevInfo->astChanInfo[u8ChnIndex].stChnParam.stChnGain.s16FrontGain = s32FointGain;

            s32Ret = MHAL_AUDIO_SetGainIn(AiDevId, s32RearGain, u8ChnIndex);
            if (MI_SUCCESS != s32Ret)
            {
                handle.OnPrintOut(handle, "Dev%d Chn%d failed to call MHAL_AUDIO_SetGainIn.\n", AiDevId, u8ChnIndex);
                return s32Ret;
            }
            pstAiDevInfo->astChanInfo[u8ChnIndex].stChnParam.stChnGain.s16RearGain = s32RearGain;
        }
        else if (8 == AiDevId)
        {
            if (u8ChnIndex < 4)
            {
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
                    handle.OnPrintOut(handle, "Dev%d Chn%d failed to call MHAL_AUDIO_SetAdcGain.\n", AiDevId, u8ChnIndex);
                    return s32Ret;
                }
                pstAiDevInfo->astChanInfo[u8ChnIndex].stChnParam.stChnGain.s16FrontGain = s32FointGain;

                s32Ret = MHAL_AUDIO_SetGainIn(AiDevId, s32RearGain, u8ChnIndex);
                if (MI_SUCCESS != s32Ret)
                {
                    handle.OnPrintOut(handle, "Dev%d Chn%d failed to call MHAL_AUDIO_SetGainIn.\n", AiDevId, u8ChnIndex);
                    return s32Ret;
                }
                pstAiDevInfo->astChanInfo[u8ChnIndex].stChnParam.stChnGain.s16RearGain = s32RearGain;
            }
            else if (u8ChnIndex < 8)
            {
                if ((s32FointGain < 0) || (s32FointGain > 4))
                {
                    handle.OnPrintOut(handle, "Illegal Foint Gain.Dev%d Only support[0,4].\n", AiDevId);
                    handle.OnPrintOut(handle, "set_ai_volume [ChnID] [Front Gain] [Rear Gain].\n");
                    return MI_AI_ERR_ILLEGAL_PARAM;
                }
                s32Ret = MHAL_AUDIO_SetDmicGain(AiDevId, s32FointGain, u8ChnIndex - 4);
                if (MI_SUCCESS != s32Ret)
                {
                    handle.OnPrintOut(handle, "Dev%d Chn%d failed to call MHAL_AUDIO_SetDmicGain.\n", AiDevId, u8ChnIndex);
                    return s32Ret;
                }
                pstAiDevInfo->astChanInfo[u8ChnIndex].stChnParam.stChnGain.s16FrontGain = s32FointGain;
            }
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Illegal command format.\n");
        handle.OnPrintOut(handle, "set_ai_volume [ChnID] [Foint Gain] [Rear Gain].\n");
        s32Ret = MI_AI_ERR_NOT_SUPPORT;
    }

    DBG_INFO(1900, "Dev%d exit %s.\n", u32DevId, __func__);

    return s32Ret;
}

static MI_S32 _MI_AI_ProcDumpPcm(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret                  = MI_SUCCESS;
    _MI_AI_DevInfo_t *pstAiDevInfo = (_MI_AI_DevInfo_t *)pUsrData;
    MI_AUDIO_DEV AiDevId           = pstAiDevInfo->AiDevId;
    MI_U8 au8FileName[256]         = "";
    MI_U32 u32OutSampleRate        = pstAiDevInfo->stDevAttr.eSamplerate;
    MI_U32 u32i;
    MI_U8 au8ModeName[10];

    DBG_INFO(1916, "Dev%d enter %s.\n", u32DevId, __func__);

    MI_SYS_BUG_ON(1918, handle.OnPrintOut == NULL);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        handle.OnPrintOut(handle, "MI_AI Dev%d is disable. \n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (argc != 3)
    {
        handle.OnPrintOut(handle, "Illegal command format.\n");
        handle.OnPrintOut(handle, "dump [Path] [ON/on/1, OFF/off/0].\n");
        return MI_AI_ERR_NOT_SUPPORT;
    }

    if ((0 == strcmp(argv[2], "ON")) || (0 == strcmp(argv[2], "on")) || (0 == strcmp(argv[2], "1")))
    {
        if (TRUE == _gastAiDumpInfo[AiDevId].bDumpEnable)
        {
            handle.OnPrintOut(handle, "MI_AI Dev%d is dumping. \n", AiDevId);
            return MI_SUCCESS;
        }

        for (u32i = 0; u32i < MI_AI_MAX_CHN_NUM; u32i++)
        {
            if ((pstAiDevInfo->astChanInfo[u32i].bChanEnable
                 && ((E_MI_AUDIO_SOUND_MODE_MONO == pstAiDevInfo->stDevAttr.eSoundmode)
                     || (E_MI_AUDIO_SOUND_MODE_STEREO == pstAiDevInfo->stDevAttr.eSoundmode)))
                || ((E_MI_AUDIO_SOUND_MODE_QUEUE == pstAiDevInfo->stDevAttr.eSoundmode) && pstAiDevInfo->astChanInfo[0].bChanEnable
                    && (u32i < pstAiDevInfo->stDevAttr.u32ChnCnt)))
            {
                memset(au8ModeName, 0, sizeof(au8ModeName));
                if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAiDevInfo->stDevAttr.eSoundmode)
                    || (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAiDevInfo->stDevAttr.eSoundmode))
                {
                    strcpy(au8ModeName, "Mono");
                }
                else
                {
                    strcpy(au8ModeName, "Stereo");
                }

                if (argv[1][strlen(argv[1]) - 1] == '/')
                {
                    sprintf(au8FileName, "%sDev%d_Chn%d_%s_%d.pcm", argv[1], AiDevId, u32i, au8ModeName, u32OutSampleRate);
                }
                else
                {
                    sprintf(au8FileName, "%s/Dev%d_Chn%d_%s_%d.pcm", argv[1], AiDevId, u32i, au8ModeName, u32OutSampleRate);
                }

                handle.OnPrintOut(handle, "File:%s\n", au8FileName);
                _gastAiDumpInfo[AiDevId].astFile[u32i] = filp_open(au8FileName, O_RDWR | O_CREAT | O_TRUNC, 0644);
                if (IS_ERR(_gastAiDumpInfo[AiDevId].astFile[u32i]))
                {
                    handle.OnPrintOut(handle, "Open Failed:%s\n", au8FileName);
                    return MI_AI_ERR_ILLEGAL_PARAM;
                }
            }
        }
        _gastAiDumpInfo[AiDevId].bDumpEnable = TRUE;
    }
    else if ((0 == strcmp(argv[2], "OFF")) || (0 == strcmp(argv[2], "off")) || (0 == strcmp(argv[2], "0")))
    {
        if (FALSE == _gastAiDumpInfo[AiDevId].bDumpEnable)
        {
            handle.OnPrintOut(handle, "MI_AI Dev%d is not dumping. \n", AiDevId);
            return MI_SUCCESS;
        }

        for (u32i = 0; u32i < MI_AI_MAX_CHN_NUM; u32i++)
        {
            if ((pstAiDevInfo->astChanInfo[u32i].bChanEnable
                 && ((E_MI_AUDIO_SOUND_MODE_MONO == pstAiDevInfo->stDevAttr.eSoundmode)
                     || (E_MI_AUDIO_SOUND_MODE_STEREO == pstAiDevInfo->stDevAttr.eSoundmode)))
                || ((E_MI_AUDIO_SOUND_MODE_QUEUE == pstAiDevInfo->stDevAttr.eSoundmode) && pstAiDevInfo->astChanInfo[0].bChanEnable
                    && (u32i < pstAiDevInfo->stDevAttr.u32ChnCnt)))
            {
                filp_close(_gastAiDumpInfo[AiDevId].astFile[u32i], NULL);
            }
        }
        _gastAiDumpInfo[AiDevId].u32Count     = 0;
        _gastAiDumpInfo[AiDevId].u32TotalSize = 0;
        _gastAiDumpInfo[AiDevId].bDumpEnable  = FALSE;
    }
    else
    {
        handle.OnPrintOut(handle, "dump [Path] [ON/OFF] ; Dump pcm data .\n");
        s32Ret = MI_AI_ERR_NOT_SUPPORT;
    }

    DBG_INFO(2035, "Dev%d exit %s.\n", u32DevId, __func__);

    return s32Ret;
}

static MI_S32 _MI_AI_ProcDumpMhalChn(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret                  = MI_SUCCESS;
    _MI_AI_DevInfo_t *pstAiDevInfo = (_MI_AI_DevInfo_t *)pUsrData;
    MI_AUDIO_DEV AiDevId           = pstAiDevInfo->AiDevId;
    MI_U8 au8FileName[256]         = "";
    MI_U32 u32OutSampleRate        = pstAiDevInfo->stDevAttr.eSamplerate;
    MI_U32 u32ChnIdx;
    MI_U32 u32MhalChnCnt = 0;

    DBG_INFO(2050, "Dev%d enter %s.\n", u32DevId, __func__);

    MI_SYS_BUG_ON(2052, handle.OnPrintOut == NULL);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        handle.OnPrintOut(handle, "MI_AI Dev%d is disable. \n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (argc != 3)
    {
        handle.OnPrintOut(handle, "Illegal command format.\n");
        handle.OnPrintOut(handle, "dump_mhal_chn [Path] [ON/on/1, OFF/off/0].\n");
        return MI_AI_ERR_NOT_SUPPORT;
    }

    if ((0 == strcmp(argv[2], "ON")) || (0 == strcmp(argv[2], "on")) || (0 == strcmp(argv[2], "1")))
    {
        if (TRUE == _gastAiDumpMhalChnInfo[AiDevId].bDumpMhalChnEnable)
        {
            handle.OnPrintOut(handle, "MI_AI Dev%d is dumping. \n", AiDevId);
            return MI_SUCCESS;
        }

        if ((0 == AiDevId) || (3 == AiDevId) || (4 == AiDevId) || (5 == AiDevId))
        {
            if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAiDevInfo->stDevAttr.eSoundmode) || (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAiDevInfo->stDevAttr.eSoundmode))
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
        else if ((1 == AiDevId) || (6 == AiDevId))
        {
            if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAiDevInfo->stDevAttr.eSoundmode) || (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAiDevInfo->stDevAttr.eSoundmode))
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
        else if ((2 == AiDevId) || (7 == AiDevId))
        {
            if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAiDevInfo->stDevAttr.eSoundmode) || (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAiDevInfo->stDevAttr.eSoundmode))
            {
                u32MhalChnCnt = pstAiDevInfo->stDevAttr.u32ChnCnt;
            }
            else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAiDevInfo->stDevAttr.eSoundmode)
            {
                u32MhalChnCnt = pstAiDevInfo->stDevAttr.u32ChnCnt * 2;
            }
        }
        else if (8 == AiDevId)
        {
            if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAiDevInfo->stDevAttr.eSoundmode) || (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAiDevInfo->stDevAttr.eSoundmode))
            {
                if (8 == pstAiDevInfo->stDevAttr.u32ChnCnt)
                {
                    u32MhalChnCnt = 8;
                }
            }
            else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAiDevInfo->stDevAttr.eSoundmode)
            {
                if (4 == pstAiDevInfo->stDevAttr.u32ChnCnt)
                {
                    u32MhalChnCnt = 8;
                }
            }
        }

        _gastAiDumpMhalChnInfo[AiDevId].u32ChnCnt = u32MhalChnCnt;

        for (u32ChnIdx = 0; u32ChnIdx < u32MhalChnCnt; u32ChnIdx++)
        {
            if (argv[1][strlen(argv[1]) - 1] == '/')
            {
                sprintf(au8FileName, "%sDev%d_Chn%d_%d.pcm", argv[1], AiDevId, u32ChnIdx, u32OutSampleRate);
            }
            else
            {
                sprintf(au8FileName, "%s/Dev%d_Chn%d_%d.pcm", argv[1], AiDevId, u32ChnIdx, u32OutSampleRate);
            }

            handle.OnPrintOut(handle, "File:%s\n", au8FileName);
            _gastAiDumpMhalChnInfo[AiDevId].astFile[u32ChnIdx] = filp_open(au8FileName, O_RDWR | O_CREAT | O_TRUNC, 0644);
            if (IS_ERR(_gastAiDumpMhalChnInfo[AiDevId].astFile[u32ChnIdx]))
            {
                handle.OnPrintOut(handle, "Open Failed:%s\n", au8FileName);
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
        }
        _gastAiDumpMhalChnInfo[AiDevId].bDumpMhalChnEnable = TRUE;
    }
    else if ((0 == strcmp(argv[2], "OFF")) || (0 == strcmp(argv[2], "off")) || (0 == strcmp(argv[2], "0")))
    {
        if (FALSE == _gastAiDumpMhalChnInfo[AiDevId].bDumpMhalChnEnable)
        {
            handle.OnPrintOut(handle, "MI_AI Dev%d is not dumping. \n", AiDevId);
            return MI_SUCCESS;
        }
        _gastAiDumpMhalChnInfo[AiDevId].bDumpMhalChnEnable = FALSE;
    }
    else
    {
        handle.OnPrintOut(handle, "dump_mhal_chn [Path] [ON/OFF] ; Dump pcm data .\n");
        s32Ret = MI_AI_ERR_NOT_SUPPORT;
    }

    DBG_INFO(2323, "Dev%d exit %s.\n", u32DevId, __func__);

    return s32Ret;
}

static MI_S32 _MI_AI_DumpPcm(_MI_AI_DumpPcmInfo_t *pstDumpInfo, MI_AI_CHN AiChn, MI_S8 *ps8Buff, MI_U32 u32Len)
{
    mm_segment_t old_fs;
    struct file *pstWriteFile = pstDumpInfo->astFile[AiChn];
    MI_SYS_BUG_ON(2332, NULL == pstWriteFile);
    old_fs = get_fs();
    set_fs(KERNEL_DS);
    vfs_write(pstWriteFile, ps8Buff, u32Len, &pstWriteFile->f_pos);
    set_fs(old_fs);
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_DumpAllChnData(_MI_AI_DumpMhalChnInfo_t *pstDumpMhalChnInfo, MI_S16 *ps16Buf, MI_U32 u32Len)
{
    MI_U32 u32i, u32ChnIdx;
    MI_S16 *ps16Sample = ps16Buf;
    mm_segment_t old_fs;

    DBG_INFO(2346, "Enter %s.\n", __func__);

    MI_SYS_BUG_ON(2349, NULL == ps16Buf);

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

    DBG_INFO(2369, "Exit %s.\n", __func__);

    return MI_SUCCESS;
}

MI_S32 mi_ai_timer_func(void *pUsrData)
{
    _MI_AI_DevInfo_t *pstDevInfo = (_MI_AI_DevInfo_t *)pUsrData;

    mi_sys_NotifyWakeupISREvent(pstDevInfo->hDevSysHandle, 0);

    return MI_SUCCESS;
}

MI_S32 _MI_AI_GetDmaChannelInfo(MI_AUDIO_DEV AiDevId, _MI_AI_DmaChannelInfo_t *pstDmaChnInfo)
{
    MI_U32 u32ChnCnt = 0;

    MI_AI_CHECK_POINTER(2389, pstDmaChnInfo);

    if ((E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
        || (E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode))
    {
        u32ChnCnt = _gastAiDevInfo[AiDevId].stDevAttr.u32ChnCnt;
    }
    else if (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
    {
        u32ChnCnt = _gastAiDevInfo[AiDevId].stDevAttr.u32ChnCnt * 2;
    }

    if ((0 == AiDevId) || (3 == AiDevId) || (4 == AiDevId) || (5 == AiDevId))
    {
        switch (u32ChnCnt)
        {
            case 1:
                pstDmaChnInfo->u32TotalChnCnt       = 2;
                pstDmaChnInfo->u32MicDataChnCnt     = 1;
                pstDmaChnInfo->u32SrcDataChnCnt     = 1;
                pstDmaChnInfo->u32GarbageDataChnCnt = 0;
                pstDmaChnInfo->eChnDataType[0]      = E_MI_AI_MIC_DATA;
                pstDmaChnInfo->eChnDataType[1]      = E_MI_AI_SRC_DATA;
                break;
            case 2:
                pstDmaChnInfo->u32TotalChnCnt       = 4;
                pstDmaChnInfo->u32MicDataChnCnt     = 2;
                pstDmaChnInfo->u32SrcDataChnCnt     = 2;
                pstDmaChnInfo->u32GarbageDataChnCnt = 0;
                pstDmaChnInfo->eChnDataType[0]      = E_MI_AI_MIC_DATA;
                pstDmaChnInfo->eChnDataType[1]      = E_MI_AI_MIC_DATA;
                pstDmaChnInfo->eChnDataType[2]      = E_MI_AI_SRC_DATA;
                pstDmaChnInfo->eChnDataType[3]      = E_MI_AI_SRC_DATA;
                break;
            case 4:
                pstDmaChnInfo->u32TotalChnCnt       = 8;
                pstDmaChnInfo->u32MicDataChnCnt     = 4;
                pstDmaChnInfo->u32SrcDataChnCnt     = 2;
                pstDmaChnInfo->u32GarbageDataChnCnt = 2;
                pstDmaChnInfo->eChnDataType[0]      = E_MI_AI_MIC_DATA;
                pstDmaChnInfo->eChnDataType[1]      = E_MI_AI_MIC_DATA;
                pstDmaChnInfo->eChnDataType[2]      = E_MI_AI_MIC_DATA;
                pstDmaChnInfo->eChnDataType[3]      = E_MI_AI_MIC_DATA;
                pstDmaChnInfo->eChnDataType[4]      = E_MI_AI_SRC_DATA;
                pstDmaChnInfo->eChnDataType[5]      = E_MI_AI_SRC_DATA;
                pstDmaChnInfo->eChnDataType[6]      = E_MI_AI_GARBAGE_DATA;
                pstDmaChnInfo->eChnDataType[7]      = E_MI_AI_GARBAGE_DATA;
                break;
            default:
                break;
        }
    }
    else if ((1 == AiDevId) || (6 == AiDevId))
    {
        switch (u32ChnCnt)
        {
            case 1:
                pstDmaChnInfo->u32TotalChnCnt       = 2;
                pstDmaChnInfo->u32MicDataChnCnt     = 1;
                pstDmaChnInfo->u32SrcDataChnCnt     = 1;
                pstDmaChnInfo->u32GarbageDataChnCnt = 0;
                pstDmaChnInfo->eChnDataType[0]      = E_MI_AI_MIC_DATA;
                pstDmaChnInfo->eChnDataType[1]      = E_MI_AI_SRC_DATA;
                break;
            case 2:
                pstDmaChnInfo->u32TotalChnCnt       = 4;
                pstDmaChnInfo->u32MicDataChnCnt     = 2;
                pstDmaChnInfo->u32SrcDataChnCnt     = 2;
                pstDmaChnInfo->u32GarbageDataChnCnt = 0;
                pstDmaChnInfo->eChnDataType[0]      = E_MI_AI_MIC_DATA;
                pstDmaChnInfo->eChnDataType[1]      = E_MI_AI_MIC_DATA;
                pstDmaChnInfo->eChnDataType[2]      = E_MI_AI_SRC_DATA;
                pstDmaChnInfo->eChnDataType[3]      = E_MI_AI_SRC_DATA;
                break;
            case 4:
                pstDmaChnInfo->u32TotalChnCnt       = 8;
                pstDmaChnInfo->u32MicDataChnCnt     = 4;
                pstDmaChnInfo->u32SrcDataChnCnt     = 2;
                pstDmaChnInfo->u32GarbageDataChnCnt = 2;
                pstDmaChnInfo->eChnDataType[0]      = E_MI_AI_GARBAGE_DATA;
                pstDmaChnInfo->eChnDataType[1]      = E_MI_AI_GARBAGE_DATA;
                pstDmaChnInfo->eChnDataType[2]      = E_MI_AI_SRC_DATA;
                pstDmaChnInfo->eChnDataType[3]      = E_MI_AI_SRC_DATA;
                pstDmaChnInfo->eChnDataType[4]      = E_MI_AI_MIC_DATA;
                pstDmaChnInfo->eChnDataType[5]      = E_MI_AI_MIC_DATA;
                pstDmaChnInfo->eChnDataType[6]      = E_MI_AI_MIC_DATA;
                pstDmaChnInfo->eChnDataType[7]      = E_MI_AI_MIC_DATA;
                break;
            default:
                break;
        }
    }
    else if ((2 == AiDevId) || (7 == AiDevId))
    {
        switch (u32ChnCnt)
        {
            case 2:
                pstDmaChnInfo->u32TotalChnCnt       = 2;
                pstDmaChnInfo->u32MicDataChnCnt     = 2;
                pstDmaChnInfo->u32SrcDataChnCnt     = 0;
                pstDmaChnInfo->u32GarbageDataChnCnt = 0;
                pstDmaChnInfo->eChnDataType[0]      = E_MI_AI_MIC_DATA;
                pstDmaChnInfo->eChnDataType[1]      = E_MI_AI_MIC_DATA;
                break;
            case 4:
                pstDmaChnInfo->u32TotalChnCnt       = 4;
                pstDmaChnInfo->u32MicDataChnCnt     = 4;
                pstDmaChnInfo->u32SrcDataChnCnt     = 0;
                pstDmaChnInfo->u32GarbageDataChnCnt = 0;
                pstDmaChnInfo->eChnDataType[0]      = E_MI_AI_MIC_DATA;
                pstDmaChnInfo->eChnDataType[1]      = E_MI_AI_MIC_DATA;
                pstDmaChnInfo->eChnDataType[2]      = E_MI_AI_MIC_DATA;
                pstDmaChnInfo->eChnDataType[3]      = E_MI_AI_MIC_DATA;
                break;
            case 8:
                pstDmaChnInfo->u32TotalChnCnt       = 8;
                pstDmaChnInfo->u32MicDataChnCnt     = 8;
                pstDmaChnInfo->u32SrcDataChnCnt     = 0;
                pstDmaChnInfo->u32GarbageDataChnCnt = 0;
                pstDmaChnInfo->eChnDataType[0]      = E_MI_AI_MIC_DATA;
                pstDmaChnInfo->eChnDataType[1]      = E_MI_AI_MIC_DATA;
                pstDmaChnInfo->eChnDataType[2]      = E_MI_AI_MIC_DATA;
                pstDmaChnInfo->eChnDataType[3]      = E_MI_AI_MIC_DATA;
                pstDmaChnInfo->eChnDataType[4]      = E_MI_AI_MIC_DATA;
                pstDmaChnInfo->eChnDataType[5]      = E_MI_AI_MIC_DATA;
                pstDmaChnInfo->eChnDataType[6]      = E_MI_AI_MIC_DATA;
                pstDmaChnInfo->eChnDataType[7]      = E_MI_AI_MIC_DATA;
                break;
            default:
                break;
        }
    }
    else if (8 == AiDevId)
    {
        if (8 == u32ChnCnt)
        {
            pstDmaChnInfo->u32TotalChnCnt       = 8;
            pstDmaChnInfo->u32MicDataChnCnt     = 8;
            pstDmaChnInfo->u32SrcDataChnCnt     = 0;
            pstDmaChnInfo->u32GarbageDataChnCnt = 0;
            pstDmaChnInfo->eChnDataType[0]      = E_MI_AI_MIC_DATA;
            pstDmaChnInfo->eChnDataType[1]      = E_MI_AI_MIC_DATA;
            pstDmaChnInfo->eChnDataType[2]      = E_MI_AI_MIC_DATA;
            pstDmaChnInfo->eChnDataType[3]      = E_MI_AI_MIC_DATA;
            pstDmaChnInfo->eChnDataType[4]      = E_MI_AI_MIC_DATA;
            pstDmaChnInfo->eChnDataType[5]      = E_MI_AI_MIC_DATA;
            pstDmaChnInfo->eChnDataType[6]      = E_MI_AI_MIC_DATA;
            pstDmaChnInfo->eChnDataType[7]      = E_MI_AI_MIC_DATA;
        }
    }
    else
    {
        DBG_ERR(2760, "Unknown device id!!!\n");
    }

    return MI_SUCCESS;
}

MI_S32 _MI_AI_GetChannelOffset(_MI_AI_DmaChannelInfo_t *pstDmaChnInfo, eDataType eChnDataType, MI_U32 u32ChnIndex,
                               MI_U32 *pu32Offset)
{
    MI_U32 u32ChnIdx           = 0;
    MI_U32 u32ChnDataTypeCount = 0;

    MI_AI_CHECK_POINTER(3234, pstDmaChnInfo);
    MI_AI_CHECK_POINTER(3235, pu32Offset);

    for (u32ChnIdx = 0; u32ChnIdx < MI_AI_MAX_CHN_NUM; u32ChnIdx++)
    {
        if (eChnDataType == pstDmaChnInfo->eChnDataType[u32ChnIdx])
        {
            if (u32ChnIndex == u32ChnDataTypeCount)
            {
                *pu32Offset = u32ChnIdx;
                break;
            }
            u32ChnDataTypeCount++;
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_AI_DeinterleaveData(MI_SYS_BufInfo_t *pstOutputBufInfo, _MI_AI_DevInfo_t *pstAiDevInfo, MI_S32 s32ChnIdx)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S16 *ps16DestAddr;
    MI_S16 *ps16SrcAddr;
    MI_U32 u32BufSize;
    MI_U32 u32BufLenSmp;
    MI_U32 u32SampleIdx;
    MI_U32 u32BitWidthByte;
    MI_U32 u32CopySize;
    MI_AUDIO_DEV AiDevId   = pstAiDevInfo->AiDevId;
    MI_U32 u32ExtAecSndChn = 0;
    _MI_AI_DmaChannelInfo_t stDmaChnInfo;
    MI_U32 u32MicChnCnt;
    MI_U32 u32MicChnIdx;
    MI_U32 u32SrcChnCnt;
    MI_U32 u32SrcChnIdx;
    MI_U32 u32MicCopyOffset = 0;
    MI_U32 u32SrcCopyOffset = 0;

    DBG_INFO(3291, "Dev%d Chn%d enter %s.\n", pstAiDevInfo->AiDevId, s32ChnIdx, __func__);

    MI_AI_CHECK_POINTER(3293, pstOutputBufInfo);
    MI_AI_CHECK_POINTER(3294, pstAiDevInfo);
    MI_AI_CHECK_CHNID(3295, pstAiDevInfo->AiDevId, s32ChnIdx);

    if (E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfo[pstAiDevInfo->AiDevId].stDevAttr.eSoundmode)
    {
        if (_gastAiDevInfo[AiDevId].astChanInfo[s32ChnIdx].stAiExtAecAttr.bEnableExtAec)
        {
            u32ExtAecSndChn = _gastAiDevInfo[AiDevId].astChanInfo[s32ChnIdx].stAiExtAecAttr.AiAecSndChn;
            MI_SYS_BUG_ON(3302, u32ExtAecSndChn >= _gastAiDevInfo[AiDevId].stDevAttr.u32ChnCnt);
        }
    }

    MI_AI_TRANS_BITWIDTH_TO_BYTE(3307, pstAiDevInfo->stDevAttr.eBitwidth, u32BitWidthByte);
    u32BufSize = pstOutputBufInfo->stRawData.u32BufSize;
    MI_AI_IMPL_GetChnDataInfo(pstAiDevInfo->AiDevId, s32ChnIdx, &u32MicChnCnt, &u32SrcChnCnt);
    u32BufLenSmp = u32BufSize / u32BitWidthByte / (u32MicChnCnt + u32SrcChnCnt);
    u32CopySize  = u32BufSize / (u32MicChnCnt + u32SrcChnCnt);

    memset(&stDmaChnInfo, 0, sizeof(_MI_AI_DmaChannelInfo_t));

    _MI_AI_GetDmaChannelInfo(pstAiDevInfo->AiDevId, &stDmaChnInfo);
    ps16DestAddr = (MI_S16 *)pstOutputBufInfo->stRawData.pVirAddr;
    MI_SYS_BUG_ON(3318, (void*)ps16DestAddr >= ((void*)pstOutputBufInfo->stRawData.pVirAddr + pstOutputBufInfo->stRawData.u32BufSize));

    ps16SrcAddr = (MI_S16 *)pstAiDevInfo->pu8TempBufAddr;
    MI_SYS_BUG_ON(3321, (void*)ps16SrcAddr >= ((void*)pstAiDevInfo->pu8TempBufAddr + pstAiDevInfo->u32TmpBufSize));

    for (u32SampleIdx = 0; u32SampleIdx < u32BufLenSmp; u32SampleIdx++)
    {
        if (E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
        {
            _MI_AI_GetChannelOffset(&stDmaChnInfo, E_MI_AI_MIC_DATA, s32ChnIdx, &u32MicCopyOffset);
            MI_SYS_BUG_ON(3330, (void*)&ps16DestAddr[u32SampleIdx] < (void*)pstOutputBufInfo->stRawData.pVirAddr);
            MI_SYS_BUG_ON(3330, (void*)&ps16DestAddr[u32SampleIdx] >= ((void*)pstOutputBufInfo->stRawData.pVirAddr + pstOutputBufInfo->stRawData.u32BufSize));
            MI_SYS_BUG_ON(3334, (void*)&ps16SrcAddr[u32MicCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt] < (void*)pstAiDevInfo->pu8TempBufAddr);
            MI_SYS_BUG_ON(3334, (void*)&ps16SrcAddr[u32MicCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt] >= ((void*)pstAiDevInfo->pu8TempBufAddr + pstAiDevInfo->u32TmpBufSize));
            ps16DestAddr[u32SampleIdx] = ps16SrcAddr[u32MicCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt];

            if (_gastAiDevInfo[AiDevId].astChanInfo[s32ChnIdx].stAiExtAecAttr.bEnableExtAec)
            {
                MI_SYS_BUG_ON(3343, (void*)&ps16DestAddr[u32SampleIdx + u32CopySize / sizeof(MI_S16)] < (void*)pstOutputBufInfo->stRawData.pVirAddr);
                MI_SYS_BUG_ON(3343, (void*)&ps16DestAddr[u32SampleIdx + u32CopySize / sizeof(MI_S16)] >= ((void*)pstOutputBufInfo->stRawData.pVirAddr + pstOutputBufInfo->stRawData.u32BufSize));
                _MI_AI_GetChannelOffset(&stDmaChnInfo, E_MI_AI_MIC_DATA, u32ExtAecSndChn, &u32SrcCopyOffset);
                MI_SYS_BUG_ON(3349, (void*)&ps16SrcAddr[u32SrcCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt] < (void*)pstAiDevInfo->pu8TempBufAddr);
                MI_SYS_BUG_ON(3349, (void*)&ps16SrcAddr[u32SrcCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt] >= ((void*)pstAiDevInfo->pu8TempBufAddr + pstAiDevInfo->u32TmpBufSize));
                ps16DestAddr[u32SampleIdx + u32CopySize / sizeof(MI_S16)] =
                    ps16SrcAddr[u32SrcCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt];
            }
            else
            {
                if ((2 != AiDevId) && (7 != AiDevId))
                {
                    for (u32SrcChnIdx = 0; u32SrcChnIdx < stDmaChnInfo.u32SrcDataChnCnt; u32SrcChnIdx++)
                    {
                        MI_SYS_BUG_ON(3367, (void*)&ps16DestAddr[u32SampleIdx + (u32CopySize * (1 + u32SrcChnIdx) / sizeof(MI_S16))] < (void*)pstOutputBufInfo->stRawData.pVirAddr);
                        MI_SYS_BUG_ON(3367, (void*)&ps16DestAddr[u32SampleIdx + (u32CopySize * (1 + u32SrcChnIdx) / sizeof(MI_S16))] >= ((void*)pstOutputBufInfo->stRawData.pVirAddr + pstOutputBufInfo->stRawData.u32BufSize));
                        _MI_AI_GetChannelOffset(&stDmaChnInfo, E_MI_AI_SRC_DATA, u32SrcChnIdx, &u32SrcCopyOffset);
                        MI_SYS_BUG_ON(3373, (void*)&ps16SrcAddr[u32SrcCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt] < (void*)pstAiDevInfo->pu8TempBufAddr);
                        MI_SYS_BUG_ON(3373, (void*)&ps16SrcAddr[u32SrcCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt] >= ((void*)pstAiDevInfo->pu8TempBufAddr + pstAiDevInfo->u32TmpBufSize));
                        ps16DestAddr[u32SampleIdx + (u32CopySize * (1 + u32SrcChnIdx) / sizeof(MI_S16))] =
                            ps16SrcAddr[u32SrcCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt];
                    }
                }
            }
        }
        else if (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
        {
            MI_SYS_BUG_ON(3385, (void*)&ps16DestAddr[u32SampleIdx * 2] < (void*)pstOutputBufInfo->stRawData.pVirAddr);
            MI_SYS_BUG_ON(3385, (void*)&ps16DestAddr[u32SampleIdx * 2] >= ((void*)pstOutputBufInfo->stRawData.pVirAddr + pstOutputBufInfo->stRawData.u32BufSize));
            _MI_AI_GetChannelOffset(&stDmaChnInfo, E_MI_AI_MIC_DATA, s32ChnIdx * 2, &u32MicCopyOffset);
            MI_SYS_BUG_ON(3391, (void*)&ps16SrcAddr[u32MicCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt] < (void*)pstAiDevInfo->pu8TempBufAddr);
            MI_SYS_BUG_ON(3391, (void*)&ps16SrcAddr[u32MicCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt] >= ((void*)pstAiDevInfo->pu8TempBufAddr + pstAiDevInfo->u32TmpBufSize));
            ps16DestAddr[u32SampleIdx * 2] = ps16SrcAddr[u32MicCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt];
            MI_SYS_BUG_ON(3397, (void*)&ps16DestAddr[u32SampleIdx * 2 + 1] < (void*)pstOutputBufInfo->stRawData.pVirAddr);
            MI_SYS_BUG_ON(3397, (void*)&ps16DestAddr[u32SampleIdx * 2 + 1] >= ((void*)pstOutputBufInfo->stRawData.pVirAddr + pstOutputBufInfo->stRawData.u32BufSize));
            _MI_AI_GetChannelOffset(&stDmaChnInfo, E_MI_AI_MIC_DATA, s32ChnIdx * 2 + 1, &u32MicCopyOffset);
            MI_SYS_BUG_ON(3403, (void*)&ps16SrcAddr[u32MicCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt] < (void*)pstAiDevInfo->pu8TempBufAddr);
            MI_SYS_BUG_ON(3403, (void*)&ps16SrcAddr[u32MicCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt] >= ((void*)pstAiDevInfo->pu8TempBufAddr + pstAiDevInfo->u32TmpBufSize));
            ps16DestAddr[u32SampleIdx * 2 + 1] = ps16SrcAddr[u32MicCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt];

            if ((2 != AiDevId) && (7 != AiDevId))
            {
                MI_SYS_BUG_ON(3415, (void*)&ps16DestAddr[u32SampleIdx * 2 + (u32CopySize * 2 / sizeof(MI_S16))] < (void*)pstOutputBufInfo->stRawData.pVirAddr);
                MI_SYS_BUG_ON(3415, (void*)&ps16DestAddr[u32SampleIdx * 2 + (u32CopySize * 2 / sizeof(MI_S16))] >= ((void*)pstOutputBufInfo->stRawData.pVirAddr + pstOutputBufInfo->stRawData.u32BufSize));
                _MI_AI_GetChannelOffset(&stDmaChnInfo, E_MI_AI_SRC_DATA, 0, &u32SrcCopyOffset);
                MI_SYS_BUG_ON(3421, (void*)&ps16SrcAddr[u32SrcCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt] < (void*)pstAiDevInfo->pu8TempBufAddr);
                MI_SYS_BUG_ON(3421, (void*)&ps16SrcAddr[u32SrcCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt] >= ((void*)pstAiDevInfo->pu8TempBufAddr + pstAiDevInfo->u32TmpBufSize));
                ps16DestAddr[u32SampleIdx * 2 + (u32CopySize * 2 / sizeof(MI_S16))] =
                    ps16SrcAddr[u32SrcCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt];
                MI_SYS_BUG_ON(3428, (void*)&ps16DestAddr[u32SampleIdx * 2 + 1 + (u32CopySize * 2 / sizeof(MI_S16))] < (void*)pstOutputBufInfo->stRawData.pVirAddr);
                MI_SYS_BUG_ON(3428, (void*)&ps16DestAddr[u32SampleIdx * 2 + 1 + (u32CopySize * 2 / sizeof(MI_S16))] >= ((void*)pstOutputBufInfo->stRawData.pVirAddr + pstOutputBufInfo->stRawData.u32BufSize));
                _MI_AI_GetChannelOffset(&stDmaChnInfo, E_MI_AI_SRC_DATA, 1, &u32SrcCopyOffset);
                MI_SYS_BUG_ON(3434, (void*)&ps16SrcAddr[u32SrcCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt] < (void*)pstAiDevInfo->pu8TempBufAddr);
                MI_SYS_BUG_ON(3434, (void*)&ps16SrcAddr[u32SrcCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt] >= ((void*)pstAiDevInfo->pu8TempBufAddr + pstAiDevInfo->u32TmpBufSize));
                ps16DestAddr[u32SampleIdx * 2 + 1 + (u32CopySize * 2 / sizeof(MI_S16))] =
                    ps16SrcAddr[u32SrcCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt];
            }
        }
        else if (E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
        {
            for (u32MicChnIdx = 0; u32MicChnIdx < u32MicChnCnt; u32MicChnIdx++)
            {
                MI_SYS_BUG_ON(3446, (void*)&ps16DestAddr[(u32MicChnIdx * u32CopySize / sizeof(MI_S16)) + u32SampleIdx] < (void*)pstOutputBufInfo->stRawData.pVirAddr);
                MI_SYS_BUG_ON(3446, (void*)&ps16DestAddr[(u32MicChnIdx * u32CopySize / sizeof(MI_S16)) + u32SampleIdx] >= ((void*)pstOutputBufInfo->stRawData.pVirAddr + pstOutputBufInfo->stRawData.u32BufSize));
                _MI_AI_GetChannelOffset(&stDmaChnInfo, E_MI_AI_MIC_DATA, u32MicChnIdx, &u32MicCopyOffset);
                MI_SYS_BUG_ON(3452, (void*)&ps16SrcAddr[u32MicCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt] < (void*)pstAiDevInfo->pu8TempBufAddr);
                MI_SYS_BUG_ON(3452, (void*)&ps16SrcAddr[u32MicCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt] >= ((void*)pstAiDevInfo->pu8TempBufAddr + pstAiDevInfo->u32TmpBufSize));
                ps16DestAddr[(u32MicChnIdx * u32CopySize / sizeof(MI_S16)) + u32SampleIdx] =
                    ps16SrcAddr[u32MicCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt];
            }

            if (2 != AiDevId)
            {
                for (u32SrcChnIdx = 0; u32SrcChnIdx < u32SrcChnCnt; u32SrcChnIdx++)
                {
                    MI_SYS_BUG_ON(3465, (void*)&ps16DestAddr[((u32MicChnCnt + u32SrcChnIdx) * u32CopySize / sizeof(MI_S16)) + u32SampleIdx] < (void*)pstOutputBufInfo->stRawData.pVirAddr);
                    MI_SYS_BUG_ON(3465, (void*)&ps16DestAddr[((u32MicChnCnt + u32SrcChnIdx) * u32CopySize / sizeof(MI_S16)) + u32SampleIdx] >= ((void*)pstOutputBufInfo->stRawData.pVirAddr + pstOutputBufInfo->stRawData.u32BufSize));
                    _MI_AI_GetChannelOffset(&stDmaChnInfo, E_MI_AI_SRC_DATA, u32SrcChnIdx, &u32SrcCopyOffset);
                    MI_SYS_BUG_ON(3471, (void*)&ps16SrcAddr[u32SrcCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt] < (void*)pstAiDevInfo->pu8TempBufAddr);
                    MI_SYS_BUG_ON(3471, (void*)&ps16SrcAddr[u32SrcCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt] >= ((void*)pstAiDevInfo->pu8TempBufAddr + pstAiDevInfo->u32TmpBufSize));
                    ps16DestAddr[((u32MicChnCnt + u32SrcChnIdx) * u32CopySize / sizeof(MI_S16)) + u32SampleIdx] =
                        ps16SrcAddr[u32SrcCopyOffset + u32SampleIdx * stDmaChnInfo.u32TotalChnCnt];
                }
            }
        }
    }

    pstOutputBufInfo->stRawData.u32ContentSize = u32BufSize;

    DBG_INFO(3484, "Dev%d Chn%d exit %s.\n", pstAiDevInfo->AiDevId, s32ChnIdx, __func__);

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_AI_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                    void *pUsrData)
{
    DBG_INFO(3493, "Enter %s.\n", __func__);
    DBG_INFO(3494, "Exit %s.\n", __func__);

    return E_MI_SYS_TASK_DONE;
}

static mi_sys_TaskStatus_e _MI_AI_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                        MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    DBG_INFO(3504, "Enter %s.\n", __func__);
    DBG_INFO(3505, "Exit %s.\n", __func__);

    return E_MI_SYS_TASK_DONE;
}

static MI_S32 _MI_AI_BarrierAsyncOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                            void *pUsrData)
{
    DBG_INFO(3514, "Enter %s.\n", __func__);
    DBG_INFO(3515, "Exit %s.\n", __func__);

    return MI_SUCCESS;
}

static mi_sys_TaskStatus_e _MI_AI_EnqueueAsyncOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                         mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_U64 u64Pts;
    _MI_AI_DevInfo_t *pstDevInfo = (_MI_AI_DevInfo_t *)pUsrData;
    MI_U32 u32ChnId              = pstOutputTask->u32ChnId;
    MI_U32 u32BitWidthByte;
    MI_AUDIO_BitWidth_e eBitWidth = pstDevInfo->stDevAttr.eBitwidth;
    MI_U32 u32ChnCopySize;
    MI_U64 u64PtsDiff, u64CompareTime;
    MI_S32 s32Ret;
    MI_U32 u32ChnIdx;
    MI_U32 u32MicDataChnCnt, u32SrcDataChnCnt;

    DBG_INFO(3539, "[Dev%d Chn%d] Enter!\n", pstDevInfo->AiDevId, u32ChnId);
    MI_AI_TRANS_BITWIDTH_TO_BYTE(3540, eBitWidth, u32BitWidthByte);

    CamOsMutexLock(&pstDevInfo->stMhalLock);
    CamOsMutexLock(&pstDevInfo->stDmaBufLock);
    CamOsMutexLock(&pstDevInfo->stTmpBufLock);

    if ((FALSE == pstDevInfo->bInitMhal) || (NULL == pstDevInfo->pu8TempBufAddr) || (NULL == pstDevInfo->pVirBufAddr))
    {
        DBG_INFO(3553, "[Dev%d Chn%d] Not init device.\n", pstDevInfo->AiDevId, u32ChnId);
        s32Ret = E_MI_SYS_TASK_DROP;
        goto UNLOCK_AND_RETURN;
    }

    if (NULL == pstOutputTask)
    {
        DBG_INFO(3560, "[Dev%d Chn%d] pstOutputTask = NULL.\n", pstDevInfo->AiDevId, u32ChnId);
        s32Ret = E_MI_SYS_TASK_RETRY_LATER;
        goto UNLOCK_AND_RETURN;
    }

    if (NULL == pstOutputTask->pastOutputPortBufInfo[0])
    {
        DBG_INFO(3567, "[Dev%d Chn%d] pastOutputPortBufInfo = NULL.\n", pstDevInfo->AiDevId, u32ChnId);
        s32Ret = E_MI_SYS_TASK_DROP;
        goto UNLOCK_AND_RETURN;
    }

    if (FALSE == pstDevInfo->astChanInfo[u32ChnId].bChanEnable)
    {
        DBG_INFO(3574, "[Dev%d Chn%d] Channel has not enable.\n", pstDevInfo->AiDevId, u32ChnId);
        s32Ret = E_MI_SYS_TASK_DROP;
        goto UNLOCK_AND_RETURN;
    }

    if (pstDevInfo->u32ChnBufferSize != pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u32BufSize)
    {
        DBG_INFO(3581, "[Dev%d Chn%d] u32ChnBufferSize[%d] != u32BufSize[%d].\n", pstDevInfo->AiDevId, u32ChnId,
                 pstDevInfo->u32ChnBufferSize, pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u32BufSize);
        s32Ret = E_MI_SYS_TASK_DROP;
        goto UNLOCK_AND_RETURN;
    }

    if ((E_MI_AUDIO_SOUND_MODE_MONO == pstDevInfo->stDevAttr.eSoundmode) && pstDevInfo->astChanInfo[u32ChnId].bExtAecSndChn)
    {
        DBG_INFO(3592, "[Dev%d Chn%d] Channel is Ext Aec Sound Chn.\n", pstDevInfo->AiDevId, u32ChnId);
        s32Ret = E_MI_SYS_TASK_DROP;
        goto UNLOCK_AND_RETURN;
    }

    if ((TRUE == pstDevInfo->astChanInfo[u32ChnId].bChanEnable)
        && (((E_MI_AUDIO_SOUND_MODE_MONO == pstDevInfo->stDevAttr.eSoundmode)
             || (E_MI_AUDIO_SOUND_MODE_STEREO == pstDevInfo->stDevAttr.eSoundmode))
            || ((E_MI_AUDIO_SOUND_MODE_QUEUE == pstDevInfo->stDevAttr.eSoundmode) && (0 == u32ChnId))))
    {
        pstDevInfo->astChanInfo[u32ChnId].u32ReadTotalFrmCnt++;
        DBG_INFO(3604, "[Dev%d Chn%d] call _MI_AI_DeinterleaveData.\n", pstDevInfo->AiDevId, u32ChnId);
        s32Ret = _MI_AI_DeinterleaveData(pstOutputTask->pastOutputPortBufInfo[0], pstDevInfo, u32ChnId);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_INFO(3608, "[Dev%d Chn%d] _MI_AI_DeinterleaveData error.\n", pstDevInfo->AiDevId, u32ChnId);
            s32Ret = E_MI_SYS_TASK_DROP;
            goto UNLOCK_AND_RETURN;
        }

        mi_sys_GetCurPts(&u64Pts);
        pstOutputTask->pastOutputPortBufInfo[0]->u64Pts = pstDevInfo->u64AiHwStartPts;
        if (0 != pstDevInfo->astChanInfo[u32ChnId].u64LastPts)
        {
            u64PtsDiff     = u64Pts - pstDevInfo->astChanInfo[u32ChnId].u64LastPts;
            u64CompareTime = (MI_U64)pstDevInfo->stDevAttr.u32PtNumPerFrm * 1000000 * 3 / pstDevInfo->stDevAttr.eSamplerate;
            if (u64PtsDiff > u64CompareTime)
            {
                DBG_INFO(3623, "Compare time[%llu]us, pts diff[%llu].Maybe it's not working properly.\n", u64CompareTime, u64PtsDiff);
            }
        }
        pstDevInfo->astChanInfo[u32ChnId].u64LastPts = u64Pts;
        pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u64SeqNum = pstDevInfo->astChanInfo[u32ChnId].u64BufIndex++;

        if (TRUE == _gastAiDumpInfo[pstDevInfo->AiDevId].bDumpEnable)
        {
            if ((E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfo[pstDevInfo->AiDevId].stDevAttr.eSoundmode)
                || (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfo[pstDevInfo->AiDevId].stDevAttr.eSoundmode))
            {
                MI_AI_IMPL_GetChnDataInfo(pstDevInfo->AiDevId, u32ChnId, &u32MicDataChnCnt, &u32SrcDataChnCnt);
                u32ChnCopySize = pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u32BufSize / (u32MicDataChnCnt + u32SrcDataChnCnt)
                                 * u32MicDataChnCnt;
                _MI_AI_DumpPcm(&_gastAiDumpInfo[pstDevInfo->AiDevId], u32ChnId,
                               (MI_S8 *)pstOutputTask->pastOutputPortBufInfo[0]->stRawData.pVirAddr, u32ChnCopySize);
            }
            else if (E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfo[pstDevInfo->AiDevId].stDevAttr.eSoundmode)
            {
                MI_AI_IMPL_GetChnDataInfo(pstDevInfo->AiDevId, u32ChnId, &u32MicDataChnCnt, &u32SrcDataChnCnt);
                u32ChnCopySize = pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u32BufSize / (u32MicDataChnCnt + u32SrcDataChnCnt)
                                 * u32MicDataChnCnt;
                for (u32ChnIdx = 0; u32ChnIdx < u32MicDataChnCnt; u32ChnIdx++)
                {
                    _MI_AI_DumpPcm(&_gastAiDumpInfo[pstDevInfo->AiDevId], u32ChnIdx,
                                   (MI_S8 *)pstOutputTask->pastOutputPortBufInfo[0]->stRawData.pVirAddr
                                       + u32ChnIdx * (u32ChnCopySize / u32MicDataChnCnt),
                                   u32ChnCopySize / u32MicDataChnCnt);
                }
            }
        }
    }

    DBG_INFO(3667, "[Dev%d Chn%d] done task!\n", pstDevInfo->AiDevId, u32ChnId);
    s32Ret = E_MI_SYS_TASK_DONE;

UNLOCK_AND_RETURN:
    CamOsMutexUnlock(&pstDevInfo->stTmpBufLock);
    CamOsMutexUnlock(&pstDevInfo->stDmaBufLock);
    CamOsMutexUnlock(&pstDevInfo->stMhalLock);

    DBG_INFO(3676, "[Dev%d Chn%d] Exit!\n", pstDevInfo->AiDevId, u32ChnId);

    return s32Ret;
}

static MI_S32 _MI_AI_OnPollingAsyncOutputTaskConfig(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig,
                                                    MI_U32 u32TimeoutMs, void *pUsrData)
{
    MI_U32 u32ChnID, u32PortId   = 0;
    _MI_AI_DevInfo_t *pstDevInfo = (_MI_AI_DevInfo_t *)pUsrData;
    MI_S32 s32ReadChnDataActualSize;
    MI_U32 u32BitWidthByte;
    MI_U32 u32SamplesPerFrm       = pstDevInfo->stDevAttr.u32PtNumPerFrm;
    MI_AUDIO_BitWidth_e eBitWidth = pstDevInfo->stDevAttr.eBitwidth;
    MI_U32 u32AiDmaDataSize       = 0;
    MI_S32 s32Ret;
    MI_U32 u32CopyDataSizeMax;
    MI_U32 u32DmaReservedSize;
    MI_S32 s32ReadActualSize;
    MI_U64 u64CurPts;
    MI_U64 u64Duration;
    MI_U32 u32ChnIndex;
    MI_BOOL bHaveChnEnable = FALSE;
    _MI_AI_DmaChannelInfo_t stDmaChnInfo;
    MI_U32 u32MicDataChnCnt, u32SrcDataChnCnt;

    DBG_INFO(3705, "[Dev%d Chn%d] Enter.\n", pstDevInfo->AiDevId, pstDevInfo->u32CurProcessChn);
    MI_AI_TRANS_BITWIDTH_TO_BYTE(3706, eBitWidth, u32BitWidthByte);

    CamOsMutexLock(&pstDevInfo->stMhalLock);
    CamOsMutexLock(&pstDevInfo->stDmaBufLock);
    CamOsMutexLock(&pstDevInfo->stTmpBufLock);

    if ((FALSE == pstDevInfo->bInitMhal) || (NULL == pstDevInfo->pu8TempBufAddr) || (NULL == pstDevInfo->pVirBufAddr))
    {
        DBG_INFO(3717, "[Dev%d Chn%d] Not init device.\n", pstDevInfo->AiDevId, pstDevInfo->u32CurProcessChn);
        s32Ret = E_MI_ERR_CHN_NOT_STARTED;
        goto UNLOCK_AND_RETURN;
    }

    if ((FALSE == pstDevInfo->bDevAttrSet) || (FALSE == pstDevInfo->bDevEnable))
    {
        DBG_INFO(3725, "[Dev%d Chn%d]Device has not been enable or set attr.\n", pstDevInfo->AiDevId, pstDevInfo->u32CurProcessChn);
        s32Ret = E_MI_ERR_CHN_NO_CONTENT;
        goto UNLOCK_AND_RETURN;
    }

    for (u32ChnIndex = 0; u32ChnIndex < pstDevInfo->stDevAttr.u32ChnCnt; u32ChnIndex++)
    {
        if (TRUE == _gastAiDevInfo[pstDevInfo->AiDevId].astChanInfo[u32ChnIndex].bChanEnable)
        {
            bHaveChnEnable = TRUE;
            break;
        }
    }

    if (FALSE == bHaveChnEnable)
    {
        DBG_INFO(3743, "[Dev%d Chn%d]Device has no enable channel.\n", pstDevInfo->AiDevId, pstDevInfo->u32CurProcessChn);
        s32Ret = E_MI_ERR_CHN_NO_CONTENT;
        goto UNLOCK_AND_RETURN;
    }

    memset(&stDmaChnInfo, 0, sizeof(_MI_AI_DmaChannelInfo_t));
    _MI_AI_GetDmaChannelInfo(pstDevInfo->AiDevId, &stDmaChnInfo);

NEXT_CHN_RETRY:
    u32ChnID = pstDevInfo->u32CurProcessChn;

    u32CopyDataSizeMax = pstDevInfo->u32TmpBufSize;
    MI_SYS_BUG_ON(3758, u32ChnID >= MI_AI_MAX_CHN_NUM);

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
                DBG_ERR(3773, "Start Pcm In error num:%d.\n", s32Ret);
            }
        }

        if (FALSE == pstDevInfo->bInitStartPcmIn)
        {
            DBG_INFO(3779, "[Dev%d Chn%d] Failed to start pcm in.\n", pstDevInfo->AiDevId, pstDevInfo->u32CurProcessChn);
            s32Ret = E_MI_ERR_CHN_NO_CONTENT;
            goto UNLOCK_AND_RETURN;
        }
    }
    else
    {
        if (FALSE == pstDevInfo->bInitStartPcmIn)
        {
            DBG_INFO(3789, "[Dev%d Chn%d] Dev never start pcm in.\n", pstDevInfo->AiDevId, pstDevInfo->u32CurProcessChn);
            s32Ret = E_MI_ERR_CHN_NO_CONTENT;
            goto UNLOCK_AND_RETURN;
        }
    }

    MI_AI_IMPL_GetChnDataInfo(pstDevInfo->AiDevId, u32ChnID, &u32MicDataChnCnt, &u32SrcDataChnCnt);

    if (0 == u32ChnID)
    {
        s32ReadChnDataActualSize = u32BitWidthByte * stDmaChnInfo.u32TotalChnCnt * u32SamplesPerFrm;
        u32DmaReservedSize       = 2 * u32BitWidthByte * stDmaChnInfo.u32TotalChnCnt;
        MI_SYS_BUG_ON(3803, s32ReadChnDataActualSize > u32CopyDataSizeMax);

        _MI_AI_CHECK_XRUN(pstDevInfo->AiDevId);

        s32Ret = MHAL_AUDIO_GetPcmInCurrDataLen(pstDevInfo->AiDevId, &u32AiDmaDataSize);
        if ((MI_SUCCESS != s32Ret) || (0 == u32AiDmaDataSize))
        {
            pstDevInfo->u32ChnBufferSize = 0;
            _MI_AI_CHECK_XRUN(pstDevInfo->AiDevId);
            DBG_INFO(3812,
                     "[Dev%d Chn%d] The result of MHAL_AUDIO_GetPcmInCurrDataLen may be XRUN!s32Ret[%d], \
                            u32AiDmaDataSize[%d]\n",
                     pstDevInfo->AiDevId, pstDevInfo->u32CurProcessChn, s32Ret, u32AiDmaDataSize);
            s32Ret = E_MI_ERR_CHN_NO_CONTENT;
            goto UNLOCK_AND_RETURN;
        }

        if (u32AiDmaDataSize < s32ReadChnDataActualSize + u32DmaReservedSize)
        {
            pstDevInfo->u32CurProcessChn = 0;
            DBG_INFO(3824, "[Dev%d Chn%d] Dma data size is not enough.u32AiDmaDataSize[%d], s32ReadChnDataActualSize[%d]\n",
                     pstDevInfo->AiDevId, pstDevInfo->u32CurProcessChn, u32AiDmaDataSize, s32ReadChnDataActualSize);
            s32Ret = E_MI_ERR_CHN_NO_CONTENT;
            goto UNLOCK_AND_RETURN;
        }

        if (FALSE != pstDevInfo->bInitAiPts)
        {
            mi_sys_GetCurPts(&u64CurPts);
            u64Duration = (MI_U64)(u32AiDmaDataSize - s32ReadChnDataActualSize) * 1000000 / u32BitWidthByte / stDmaChnInfo.u32TotalChnCnt
                          / pstDevInfo->stDevAttr.eSamplerate;
            pstDevInfo->u64AiHwStartPts = u64CurPts - u64Duration;
        }

        if (FALSE != pstDevInfo->bInitStartPcmIn)
        {
            _MI_AI_CHECK_XRUN(pstDevInfo->AiDevId);
        }

        if (FALSE != pstDevInfo->bInitStartPcmIn)
        {
            if (NULL != pstDevInfo->pu8TempBufAddr)
            {
                s32ReadActualSize = MHAL_AUDIO_ReadDataIn(pstDevInfo->AiDevId, pstDevInfo->pu8TempBufAddr, s32ReadChnDataActualSize, TRUE);
            }
            else
            {
                DBG_INFO(3856, "[Dev%d Chn%d] Tmp buffer is NULL.\n", pstDevInfo->AiDevId, pstDevInfo->u32CurProcessChn);
                s32Ret = E_MI_ERR_CHN_NO_CONTENT;
                goto UNLOCK_AND_RETURN;
            }

            if (s32ReadActualSize > 0)
            {
                pstDevInfo->bReadDataSuccess = TRUE;
                if (s32ReadActualSize != s32ReadChnDataActualSize)
                {
                    DBG_WRN(3867, "s32ReadActualSize:%d, s32ReadChnDataActualSize:%d.\n", s32ReadActualSize, s32ReadChnDataActualSize);
                }
            }
            else
            {
                _MI_AI_CHECK_XRUN(pstDevInfo->AiDevId);
                pstDevInfo->bReadDataSuccess = FALSE;
                DBG_WRN(3874, "s32ReadActualSize = %d.\n", s32ReadActualSize);
            }
        }
        else
        {
            pstDevInfo->bReadDataSuccess = FALSE;
        }

        if (FALSE == pstDevInfo->bReadDataSuccess)
        {
            pstDevInfo->u32CurProcessChn = 0;
            DBG_INFO(3885, "[Dev%d Chn%d] Failed to read data from mhal.\n", pstDevInfo->AiDevId, pstDevInfo->u32CurProcessChn);
            s32Ret = E_MI_ERR_CHN_NO_CONTENT;
            goto UNLOCK_AND_RETURN;
        }

        if (TRUE == _gastAiDumpInfo[pstDevInfo->AiDevId].bDumpEnable)
        {
            _gastAiDumpInfo[pstDevInfo->AiDevId].u32Count++;
            _gastAiDumpInfo[pstDevInfo->AiDevId].u32TotalSize += s32ReadActualSize / stDmaChnInfo.u32TotalChnCnt;
            if (0 == _gastAiDumpInfo[pstDevInfo->AiDevId].u32Count % 100)
            {
                DBG_INFO(3902, "MI AI Dump, Frame Count:%d, TotalSize:%d\n", _gastAiDumpInfo[pstDevInfo->AiDevId].u32Count,
                         _gastAiDumpInfo[pstDevInfo->AiDevId].u32TotalSize);
            }
        }

        if (TRUE == _gastAiDumpMhalChnInfo[pstDevInfo->AiDevId].bDumpMhalChnEnable)
        {
            _MI_AI_DumpAllChnData(&_gastAiDumpMhalChnInfo[pstDevInfo->AiDevId], (MI_S16 *)pstDevInfo->pu8TempBufAddr,
                                  s32ReadChnDataActualSize);
        }

        pstDevInfo->u32ChnBufferSize = s32ReadActualSize / stDmaChnInfo.u32TotalChnCnt * (u32MicDataChnCnt + u32SrcDataChnCnt);
    }

    if ((E_MI_AUDIO_SOUND_MODE_MONO == pstDevInfo->stDevAttr.eSoundmode) || (E_MI_AUDIO_SOUND_MODE_STEREO == pstDevInfo->stDevAttr.eSoundmode))
    {
        pstDevInfo->u32CurProcessChn++;
        if ((E_MI_AUDIO_SOUND_MODE_MONO == pstDevInfo->stDevAttr.eSoundmode)
            && (pstDevInfo->u32CurProcessChn > pstDevInfo->stDevAttr.u32ChnCnt)
            && (FALSE != pstDevInfo->astChanInfo[pstDevInfo->u32CurProcessChn].bExtAecSndChn))
        {
            pstDevInfo->u32CurProcessChn++;
        }
        if (pstDevInfo->u32CurProcessChn >= pstDevInfo->stDevAttr.u32ChnCnt)
        {
            pstDevInfo->u32CurProcessChn = 0;
        }
    }
    else if (E_MI_AUDIO_SOUND_MODE_QUEUE == pstDevInfo->stDevAttr.eSoundmode)
    {
        pstDevInfo->u32CurProcessChn = 0;
    }

    if ((FALSE == pstDevInfo->astChanInfo[u32ChnID].bChanEnable) || (FALSE != pstDevInfo->astChanInfo[u32ChnID].bExtAecSndChn))
    {
        DBG_INFO(3946, "[Dev%d Chn%d] This channel is disable or this channel is a external Aec sound channel.\n", pstDevInfo->AiDevId,
                 pstDevInfo->u32CurProcessChn);
        goto NEXT_CHN_RETRY;
    }

    pstOutBufConfig->u32ChnId                                                = u32ChnID;
    pstOutBufConfig->bNeedAllocOutputBuf[u32PortId]                          = TRUE;
    pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].eBufType          = E_MI_SYS_BUFDATA_RAW;
    pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].u32Flags          = MI_SYS_MAP_VA;
    pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stRawCfg.u32Size  = pstDevInfo->u32ChnBufferSize;
    pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].u64TargetPts      = pstDevInfo->u64AiHwStartPts;
    s32Ret                                                                   = MI_SUCCESS;
    DBG_INFO(3960, "[Dev%d Chn%d] onPolling success!\n", pstDevInfo->AiDevId, pstDevInfo->u32CurProcessChn);

UNLOCK_AND_RETURN:
    CamOsMutexUnlock(&pstDevInfo->stTmpBufLock);
    CamOsMutexUnlock(&pstDevInfo->stDmaBufLock);
    CamOsMutexUnlock(&pstDevInfo->stMhalLock);
    DBG_INFO(3968, "[Dev%d Chn%d] Exit!\n", pstDevInfo->AiDevId, pstDevInfo->u32CurProcessChn);

    return s32Ret;
}

static MI_S32 _MI_AI_CreateDevice(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    mi_sys_ModuleDevInfo_t stModInfo;
    MI_SYS_DRV_HANDLE hDevSysHandle = NULL;
    mi_sys_ModuleDevProcfsOps_t pstModuleProcfsOps;

    DBG_INFO(3989, "Dev%d enter %s.\n", AiDevId, __func__);

    MI_AI_CHECK_DEVID(3992, AiDevId);

    memset(&stModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    stModInfo.eModuleId                                       = E_MI_MODULE_ID_AI;
    stModInfo.u32DevId                                        = AiDevId;
    stModInfo.u32DevInputPortNum                              = 0;
    stModInfo.u32DevOutputPortNum                             = 1;
    stModInfo.u32DevChnNum                                    = MI_AI_MAX_CHN_NUM;
    stModInfo.u32DevPassNum                                   = 1;
    stModInfo.astDevPassOps[0].EnqueueAsyncOutputTask         = _MI_AI_EnqueueAsyncOutputTask;
    stModInfo.astDevPassOps[0].BarrierAsyncOutputTask         = _MI_AI_BarrierAsyncOutputTask;
    stModInfo.astDevPassOps[0].CheckOutputTaskStatus          = _MI_AI_CheckOutputTaskStatus;
    stModInfo.astDevPassOps[0].DequeueOutputTask              = _MI_AI_DequeueOutputTask;
    stModInfo.astDevPassOps[0].OnPollingAsyncOutputTaskConfig = _MI_AI_OnPollingAsyncOutputTaskConfig;
    stModInfo.u32ThreadPriority                               = ThreadPriority;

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
        DBG_ERR(4032, "MI AI device %d fail to register dev.\n", AiDevId);
        return MI_AI_ERR_BUSY;
    }
    _gastAiDevInfo[AiDevId].hDevSysHandle = hDevSysHandle;

    mi_sys_RegistCommand("set_ai_volume", 3, _MI_AI_ProcSetAiVolume, hDevSysHandle);
    mi_sys_RegistCommand("dump", 2, _MI_AI_ProcDumpPcm, hDevSysHandle);
    mi_sys_RegistCommand("dump_mhal_chn", 2, _MI_AI_ProcDumpMhalChn, hDevSysHandle);

    DBG_INFO(4047, "Dev%d exit %s.\n", AiDevId, __func__);

    return s32Ret;
}

static MI_S32 _MI_AI_DestroyDevice(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(4062, "Dev%d enter %s", AiDevId, __func__);

    MI_AI_CHECK_DEVID(4065, AiDevId);
    s32Ret = mi_sys_UnRegisterDev(_gastAiDevInfo[AiDevId].hDevSysHandle);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4069, "MI AI device %d fail to unregister dev.\n", AiDevId);
    }

    DBG_INFO(4072, "Dev%d exit %s", AiDevId, __func__);
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_InitData(_MI_AI_DevInfo_t *pstData, MI_AUDIO_DEV AiDevId)
{
    MI_U32 u32ChnIdx;

    DBG_INFO(4081, "Dev%d enter %s.\n", AiDevId, __func__);

    memset(pstData, 0, sizeof(_MI_AI_DevInfo_t));
    pstData->AiDevId = AiDevId;
    CamOsMutexInit(&pstData->stMhalLock);
    CamOsMutexInit(&pstData->stDmaBufLock);
    CamOsMutexInit(&pstData->stTmpBufLock);

    for (u32ChnIdx = 0; u32ChnIdx < MI_AI_MAX_CHN_NUM; u32ChnIdx++)
    {
        pstData->astChanInfo[u32ChnIdx].s32ChnId = u32ChnIdx;
    }

    DBG_INFO(4094, "Dev%d exit %s.\n", AiDevId, __func__);

    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_DeInitData(_MI_AI_DevInfo_t *pstData, MI_AUDIO_DEV AiDevId)
{
    DBG_INFO(4101, "Dev%d enter %s.\n", AiDevId, __func__);

    CamOsMutexDestroy(&pstData->stMhalLock);
    CamOsMutexDestroy(&pstData->stDmaBufLock);
    CamOsMutexDestroy(&pstData->stTmpBufLock);
    memset(pstData, 0, sizeof(_MI_AI_DevInfo_t));
    pstData->AiDevId = AiDevId;
    DBG_INFO(4108, "Dev%d exit %s.\n", AiDevId, __func__);

    return MI_SUCCESS;
}

MI_S32 _MI_AI_Init(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AUDIO_DEV AiDevId;
    MI_U8 u8ChnIdx;

    DBG_INFO(4120, "Enter %s.\n", __func__);

    if (CamOsAtomicRead(&stAiRefCount) != 0)
    {
        DBG_INFO(4125, "Ai module is already init.\n");
        CamOsAtomicIncReturn(&stAiRefCount);
        DBG_INFO(4127, "Exit %s.\n", __func__);
        return MI_SUCCESS;
    }

    for (AiDevId = 0; AiDevId < MI_AI_MAX_DEV_NUM; AiDevId++)
    {
        _MI_AI_IMPL_InitData(&_gastAiDevInfo[AiDevId], AiDevId);
        memset(_gastAiDumpInfo, 0, sizeof(_gastAiDumpInfo));
        memset(_gastAiDumpMhalChnInfo, 0, sizeof(_gastAiDumpMhalChnInfo));
    }

    s32Ret = MHAL_AUDIO_Init(NULL);
    if (MI_SUCCESS == s32Ret)
    {
        DBG_INFO(4150, "MI_AI init success. \n");
    }
    else
    {
        DBG_ERR(4154, "MI_AI init fail. \n");
        return s32Ret;
    }

    for (u8ChnIdx = 0; u8ChnIdx < 2; u8ChnIdx++)
    {
        s32Ret = MHAL_AUDIO_SetAdcGain(0, 2, u8ChnIdx);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(4166, "Failed to init adc gain.\n");
            break;
        }

        s32Ret = MHAL_AUDIO_SetGainIn(0, 0, u8ChnIdx);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(4173, "Failed to init digital gain.\n");
            break;
        }

        s32Ret = MHAL_AUDIO_SetAdcGain(4, 2, u8ChnIdx);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(4181, "Failed to init adc gain.\n");
            break;
        }

        s32Ret = MHAL_AUDIO_SetGainIn(4, 0, u8ChnIdx);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(4188, "Failed to init digital gain.\n");
            break;
        }
    }

    for (u8ChnIdx = 0; u8ChnIdx < 4; u8ChnIdx++)
    {
        s32Ret = MHAL_AUDIO_SetDmicGain(1, 0, u8ChnIdx);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(4219, "Failed to init dmic gain.\n");
            break;
        }
    }

    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4226, "Failed to init Ai Gain.\n");
        return s32Ret;
    }
    else
    {
        DBG_INFO(4231, "Init Ai Gain.\n");
    }

    CamOsAtomicIncReturn(&stAiRefCount);
    DBG_INFO(4239, "Init Ai success.\n");
    DBG_INFO(4240, "Exit %s.\n", __func__);
    return s32Ret;
}

MI_S32 _MI_AI_DeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AUDIO_DEV AiDevId;
    MI_S32 s32ChanlIdx;

    DBG_INFO(4250, "Enter %s.\n", __func__);

    if (CamOsAtomicDecReturn(&stAiRefCount) == 0)
    {
        for (AiDevId = 0; AiDevId < MI_AI_MAX_DEV_NUM; AiDevId++)
        {
            for (s32ChanlIdx = 0; s32ChanlIdx < MI_AI_MAX_CHN_NUM; s32ChanlIdx++)
            {
                if (TRUE == _gastAiDevInfo[AiDevId].astChanInfo[s32ChanlIdx].bChanEnable)
                {
                    s32Ret = MI_AI_IMPL_DisableChn(AiDevId, s32ChanlIdx);
                    if (MI_SUCCESS != s32Ret)
                    {
                        DBG_ERR(4268, "Dev%d Chn%d MI_AI_IMPL_DisableChn failed.\n", AiDevId, s32ChanlIdx);
                    }
                }
            }

            if (TRUE == _gastAiDevInfo[AiDevId].bDevEnable)
            {
                s32Ret = MI_AI_IMPL_Disable(AiDevId);
                if (MI_SUCCESS != s32Ret)
                {
                    DBG_ERR(4278, "Dev%d MI_AI_IMPL_Disable failed.\n", AiDevId);
                }
            }
            _MI_AI_IMPL_DeInitData(&_gastAiDevInfo[AiDevId], AiDevId);
        }

        MHAL_AUDIO_DeInit();
        if (MI_SUCCESS == s32Ret)
        {
            DBG_INFO(4288, "MI_AI Deinit success. \n");
        }
        else
        {
            DBG_ERR(4292, "MI_AI Deinit fail.\n");
        }

        DBG_INFO(4295, "Deinit Ai success.\n");
    }

    DBG_INFO(4301, "Exit %s.\n", __func__);
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_AllocDmaBuffer(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MS_U32 u32BlkSize;
    MI_U32 u32BitWidthByte;
    const MI_SYSCFG_MmapInfo_t *pstMmapInfo = NULL;
    MI_U8 u8PrivatePoolName[64];

    DBG_INFO(4313, "Dev%d enter %s.\n", AiDevId, __func__);

    MI_AI_TRANS_BITWIDTH_TO_BYTE(4317, _gastAiDevInfo[AiDevId].stDevAttr.eBitwidth, u32BitWidthByte);

    if ((0 != DmaBufferSize) && (0 == DmaBufferSize % 4096))
    {
        DBG_INFO(4324, "Dev%d use dma buffer size from customer!!!\n", AiDevId);
        DBG_INFO(4325, "Dev%d dma Buffer Size:%u\n", AiDevId, DmaBufferSize);
        u32BlkSize = DmaBufferSize;
    }
    else
    {
        DBG_INFO(4330, "Dev%d use dma buffer size from SDK setting!!!\n", AiDevId);
        u32BlkSize = (_gastAiDevInfo[AiDevId].stDevAttr.eSamplerate * u32BitWidthByte + 1) * 8;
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
        DBG_INFO(4354, "Dev%d AI Addr =  0x%x \n", AiDevId, pstMmapInfo->u32Addr);
        DBG_INFO(4355, "Dev%d AI size =  0x%x \n", AiDevId, pstMmapInfo->u32Size);
        _gastAiDevInfo[AiDevId].u64PhyBufAddr = pstMmapInfo->u32Addr;
    }
    else
    {
        memset(u8PrivatePoolName, 0, sizeof(u8PrivatePoolName));
        snprintf(u8PrivatePoolName, sizeof(u8PrivatePoolName) - 1, "ai-Dev%d-dma", AiDevId);

        s32Ret = mi_sys_PrivateDevChnHeapAlloc(_gastAiDevInfo[AiDevId].hDevSysHandle, 0, NULL, u8PrivatePoolName, u32BlkSize,
                                               &_gastAiDevInfo[AiDevId].u64PhyBufAddr, FALSE);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(4373, "Dev%d fail to alloc sys private device channel heap!!!\n", AiDevId);
            goto ERROR_RETURN;
        }
        DBG_INFO(4377, "Dev%d alloc dma buffer by mi_sys_PrivateDevChnHeapAlloc, phy addr[%lld] len[%d].\n", AiDevId,
                 _gastAiDevInfo[AiDevId].u64PhyBufAddr, u32BlkSize);
    }

    _gastAiDevInfo[AiDevId].pVirBufAddr = mi_sys_Vmap(_gastAiDevInfo[AiDevId].u64PhyBufAddr, u32BlkSize, FALSE);
    if (NULL == _gastAiDevInfo[AiDevId].pVirBufAddr)
    {
        DBG_ERR(4384, "Dev%d fail to vmap alloc buffer!!!\n", AiDevId);
        goto FREE_MMA_BUF;
    }
    DBG_INFO(4387, "Dev %d ai mma buffer addr, phy addr[%llu] vir addr[%p], phy[%llu] vir[%d].\n", AiDevId,
             _gastAiDevInfo[AiDevId].u64PhyBufAddr, _gastAiDevInfo[AiDevId].pVirBufAddr, _gastAiDevInfo[AiDevId].u64PhyBufAddr % 8,
             ((MI_U32)_gastAiDevInfo[AiDevId].pVirBufAddr) % 8);

    memset(_gastAiDevInfo[AiDevId].pVirBufAddr, 0, u32BlkSize);

    DBG_INFO(4393, "Dev%d exit %s.\n", AiDevId, __func__);
    return MI_SUCCESS;

FREE_MMA_BUF:
    if ((NULL != pstMmapInfo) && (_gastAiDevInfo[AiDevId].u32DmaBufSize <= pstMmapInfo->u32Size))
    {
        DBG_INFO(4398, "AI Free buffer =  0x%x \n", pstMmapInfo->u32Addr);
    }
    else
    {
        s32Ret = mi_sys_PrivateDevChnHeapFree(_gastAiDevInfo[AiDevId].hDevSysHandle, 0, _gastAiDevInfo[AiDevId].u64PhyBufAddr);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(4405, "Dev%d fail to free sys private device channel heap!!!", AiDevId);
        }
        else
        {
            s32Ret = MI_AI_ERR_BUSY;
        }
    }

ERROR_RETURN:
    DBG_INFO(4413, "Dev%d exit %s failed.\n", AiDevId, __func__);
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_FreeDmaBuffer(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret                           = MI_SUCCESS;
    const MI_SYSCFG_MmapInfo_t *pstMmapInfo = NULL;

    DBG_INFO(4422, "Dev%d enter %s.\n", AiDevId, __func__);

    MI_AI_CHECK_DEVID(4424, AiDevId);

    mi_sys_UnVmap(_gastAiDevInfo[AiDevId].pVirBufAddr);
    _gastAiDevInfo[AiDevId].pVirBufAddr = NULL;

    MI_SYSCFG_GetMmapInfo("E_MMAP_ID_AI", &pstMmapInfo);
    if ((NULL != pstMmapInfo) && (_gastAiDevInfo[AiDevId].u32DmaBufSize <= pstMmapInfo->u32Size))
    {
        DBG_INFO(4432, "Dev%d AI Free buffer =  0x%x \n", AiDevId, pstMmapInfo->u32Addr);
    }
    else
    {
        s32Ret = mi_sys_PrivateDevChnHeapFree(_gastAiDevInfo[AiDevId].hDevSysHandle, 0, _gastAiDevInfo[AiDevId].u64PhyBufAddr);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(4439, "Dev%d fail to free sys private device channel heap!!!", AiDevId);
        }
        _gastAiDevInfo[AiDevId].u64PhyBufAddr = 0;
    }

    DBG_INFO(4444, "Dev%d exit %s.\n", AiDevId, __func__);

    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_InitMhal(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret    = MI_SUCCESS;
    MI_U32 u32ChnCnt = 0;
    MI_U32 u32BitWidthByte;
    MHAL_AUDIO_PcmCfg_t stDmaConfig;
    MHAL_AUDIO_I2sCfg_t stI2sConfig;
    MHAL_AUDIO_DEV AiMhalDevId;

    DBG_INFO(4457, "Dev%d enter %s.\n", AiDevId, __func__);

    MI_AI_CHECK_BITWIDTH(4460, _gastAiDevInfo[AiDevId].stDevAttr.eBitwidth);

    AiMhalDevId = AiDevId;

    if ((E_MI_AUDIO_SAMPLE_RATE_8000 != _gastAiDevInfo[AiDevId].stDevAttr.eSamplerate)
        && (E_MI_AUDIO_SAMPLE_RATE_16000 != _gastAiDevInfo[AiDevId].stDevAttr.eSamplerate)
        && (E_MI_AUDIO_SAMPLE_RATE_32000 != _gastAiDevInfo[AiDevId].stDevAttr.eSamplerate)
        && (E_MI_AUDIO_SAMPLE_RATE_48000 != _gastAiDevInfo[AiDevId].stDevAttr.eSamplerate))
    {
        DBG_ERR(4470, "Dev%d Ai does not support this samplerate[%d]!!!\n", AiDevId, _gastAiDevInfo[AiDevId].stDevAttr.eSamplerate);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }

    if (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
    {
        u32ChnCnt = _gastAiDevInfo[AiDevId].stDevAttr.u32ChnCnt * 2;
    }
    else if ((E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
             || (E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode))
    {
        u32ChnCnt = _gastAiDevInfo[AiDevId].stDevAttr.u32ChnCnt;
    }

    DBG_INFO(4485, "Dev%d init dma attr.\n", AiDevId);
    _gastAiDevInfo[AiDevId].bInterleaved = TRUE;
    memset(&stDmaConfig, 0, sizeof(stDmaConfig));
    stDmaConfig.eRate        = (MHAL_AUDIO_Rate_e)_gastAiDevInfo[AiDevId].stDevAttr.eSamplerate;
    stDmaConfig.eWidth       = (MHAL_AUDIO_BitWidth_e)_gastAiDevInfo[AiDevId].stDevAttr.eBitwidth;
    stDmaConfig.u16Channels  = u32ChnCnt;
    stDmaConfig.bInterleaved = _gastAiDevInfo[AiDevId].bInterleaved;
    MI_AI_TRANS_BITWIDTH_TO_BYTE(4492, stDmaConfig.eWidth, u32BitWidthByte);
    stDmaConfig.u32PeriodSize = _gastAiDevInfo[AiDevId].stDevAttr.u32PtNumPerFrm * (stDmaConfig.u16Channels * u32BitWidthByte);
    stDmaConfig.phyDmaAddr    = _gastAiDevInfo[AiDevId].u64PhyBufAddr;
    stDmaConfig.u32BufferSize = _gastAiDevInfo[AiDevId].u32DmaBufSize;
    stDmaConfig.pu8DmaArea    = _gastAiDevInfo[AiDevId].pVirBufAddr;

    s32Ret = MHAL_AUDIO_ConfigPcmIn(AiMhalDevId, &stDmaConfig);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4508, "Dev%d fail to call MHAL_AUDIO_ConfigPcmIn.\n", AiDevId);
        return s32Ret;
    }
    else
    {
        DBG_INFO(4513, "Dev%d MHAL_AUDIO_ConfigPcmIn success!!!\n", AiDevId);
    }

    if ((2 == AiDevId) || (7 == AiDevId))
    {
        DBG_INFO(4528, "Dev%d init i2s attr.\n", AiDevId);
        memset(&stI2sConfig, 0, sizeof(stI2sConfig));
        stI2sConfig.eMode  = (MHAL_AUDIO_I2sMode_e)_gastAiDevInfo[AiDevId].stDevAttr.eWorkmode;
        stI2sConfig.eWidth = (MHAL_AUDIO_BitWidth_e)_gastAiDevInfo[AiDevId].stDevAttr.eBitwidth;
        stI2sConfig.eFmt   = (MHAL_AUDIO_I2sFmt_e)_gastAiDevInfo[AiDevId].stDevAttr.WorkModeSetting.stI2sConfig.eFmt;
        stI2sConfig.eMck   = (MHAL_AUDIO_I2sMck_e)_gastAiDevInfo[AiDevId].stDevAttr.WorkModeSetting.stI2sConfig.eMclk;
        stI2sConfig.eRate  = (MHAL_AUDIO_Rate_e)_gastAiDevInfo[AiDevId].stDevAttr.eSamplerate;

        if (TRUE == _gastAiDevInfo[AiDevId].stDevAttr.WorkModeSetting.stI2sConfig.bSyncClock)
        {
            stI2sConfig.e4WireMode = E_MHAL_AUDIO_4WIRE_ON;
        }

        stI2sConfig.u16Channels = u32ChnCnt;
        if (stI2sConfig.u16Channels <= 1)
        {
            stI2sConfig.u16Channels = 2;
        }

        if ((E_MI_AUDIO_MODE_TDM_MASTER == _gastAiDevInfo[AiDevId].stDevAttr.eWorkmode)
            || (E_MI_AUDIO_MODE_TDM_SLAVE == _gastAiDevInfo[AiDevId].stDevAttr.eWorkmode))
        {
            stI2sConfig.u16Channels = _gastAiDevInfo[AiDevId].stDevAttr.WorkModeSetting.stI2sConfig.u32TdmSlots;
        }

        switch (_gastAiDevInfo[AiDevId].stDevAttr.WorkModeSetting.stI2sConfig.eI2sBitWidth)
        {
            case E_MI_AUDIO_BIT_WIDTH_16:
                stI2sConfig.eWidth = E_MHAL_AUDIO_BITWIDTH_16;
                break;
            case E_MI_AUDIO_BIT_WIDTH_32:
                stI2sConfig.eWidth = E_MHAL_AUDIO_BITWIDTH_32;
                break;
            default:
                break;
        }

        s32Ret = MHAL_AUDIO_ConfigI2sIn(AiMhalDevId, &stI2sConfig);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(4598, "Dev%d fail to call MHAL_AUDIO_ConfigI2sIn.\n", AiDevId);
            return s32Ret;
        }
        else
        {
            DBG_INFO(4603, "Dev%d MHAL_AUDIO_ConfigI2sIn success!!!\n", AiDevId);
        }
    }

    s32Ret = MHAL_AUDIO_OpenPcmIn(AiMhalDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4610, "Dev%d fail to call MHAL_AUDIO_OpenPcmIn.\n", AiDevId);
        return s32Ret;
    }
    else
    {
        DBG_INFO(4615, "Dev%d MHAL_AUDIO_OpenPcmIn success!!!\n", AiDevId);
    }

    _gastAiDevInfo[AiDevId].bInitMhal = TRUE;

    DBG_INFO(4620, "Dev%d exit %s.\n", AiDevId, __func__);

    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_DeinitMhal(MI_AUDIO_DEV AiDevId, MI_BOOL bStop)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_AUDIO_DEV AiMhalDevId;

    DBG_INFO(4630, "Dev%d bStop[%d] enter %s.\n", AiDevId, bStop, __func__);

    MI_AI_CHECK_DEVID(4632, AiDevId);

    AiMhalDevId = AiDevId;
    if (FALSE != bStop)
    {
        if (TRUE == _gastAiDevInfo[AiDevId].bInitStartPcmIn)
        {
            s32Ret = MHAL_AUDIO_StopPcmIn(AiMhalDevId);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(4642, "Dev%d fail to call MHAL_AUDIO_StopPcmIn.\n", AiDevId);
                goto UNLOCK_AND_RETURN;
            }
            else
            {
                DBG_INFO(4647, "Dev%d MHAL_AUDIO_StopPcmIn success.\n", AiDevId);
            }
        }
        _gastAiDevInfo[AiDevId].bInitStartPcmIn = FALSE;
    }

    s32Ret = MHAL_AUDIO_ClosePcmIn(AiMhalDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(4657, "Dev%d fail to call MHAL_AUDIO_ClosePcmIn.\n", AiDevId);
        goto UNLOCK_AND_RETURN;
    }
    else
    {
        DBG_INFO(4662, "Dev%d MHAL_AUDIO_ClosePcmIn success.\n", AiDevId);
    }

    _gastAiDevInfo[AiDevId].bInitMhal = FALSE;

UNLOCK_AND_RETURN:
    DBG_INFO(4670, "Dev%d bStop[%d] exit %s.\n", AiDevId, bStop, __func__);

    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_InitTimer(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret      = MI_SUCCESS;
    MI_U32 u32WakeUpMs = 0;

    DBG_INFO(4679, "Dev%d enter %s.\n", AiDevId, __func__);

    if ((E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
        || (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode))
    {
        u32WakeUpMs = (MI_U64)_gastAiDevInfo[AiDevId].stDevAttr.u32PtNumPerFrm * 1000000000 / _gastAiDevInfo[AiDevId].stDevAttr.eSamplerate
                      / _gastAiDevInfo[AiDevId].stDevAttr.u32ChnCnt / 2000000;
    }
    else if (E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
    {
        u32WakeUpMs = (MI_U64)_gastAiDevInfo[AiDevId].stDevAttr.u32PtNumPerFrm * 1000000000 / _gastAiDevInfo[AiDevId].stDevAttr.eSamplerate
                      / 2000000;
    }
    u32WakeUpMs = (0 == u32WakeUpMs) ? 1 : u32WakeUpMs;

    s32Ret = mi_sys_RegisterHwTimer(_gastAiDevInfo[AiDevId].hDevSysHandle, mi_ai_timer_func, &_gastAiDevInfo[AiDevId], u32WakeUpMs,
                                    &_gastAiDevInfo[AiDevId].pHwTimerHandle);
    if (MI_SUCCESS == s32Ret)
    {
        s32Ret = mi_sys_EnableTimer(_gastAiDevInfo[AiDevId].hDevSysHandle, _gastAiDevInfo[AiDevId].pHwTimerHandle);
    }

    DBG_INFO(4703, "Dev%d exit %s.\n", AiDevId, __func__);

    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_DeinitTimer(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(4712, "Dev%d enter %s.\n", AiDevId, __func__);

    s32Ret = mi_sys_DisableTimer(_gastAiDevInfo[AiDevId].hDevSysHandle, _gastAiDevInfo[AiDevId].pHwTimerHandle);
    if (MI_SUCCESS == s32Ret)
    {
        s32Ret = mi_sys_UnRegisterHwTimer(_gastAiDevInfo[AiDevId].hDevSysHandle, _gastAiDevInfo[AiDevId].pHwTimerHandle);
        _gastAiDevInfo[AiDevId].pHwTimerHandle = NULL;
    }
    DBG_INFO(4720, "Dev%d exit %s.\n", AiDevId, __func__);

    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_AllocTmpBuffer(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32TempBufSize;
    MI_AUDIO_BitWidth_e eBitWidth = _gastAiDevInfo[AiDevId].stDevAttr.eBitwidth;
    MI_U32 u32SamplesPerFrm       = _gastAiDevInfo[AiDevId].stDevAttr.u32PtNumPerFrm;
    MI_U32 u32BitWidthByte;

    DBG_INFO(4733, "Dev%d enter %s.\n", AiDevId, __func__);

    MI_AI_TRANS_BITWIDTH_TO_BYTE(4737, eBitWidth, u32BitWidthByte);

    u32TempBufSize                          = u32SamplesPerFrm * u32BitWidthByte * MI_AI_MAX_CHN_NUM;
    _gastAiDevInfo[AiDevId].u32TmpBufSize  = u32TempBufSize;
    _gastAiDevInfo[AiDevId].pu8TempBufAddr = CamOsMemAlloc(u32TempBufSize);
    if (NULL == _gastAiDevInfo[AiDevId].pu8TempBufAddr)
    {
        DBG_ERR(4745, "Dev%d kmalloc tmp buffer failed.\n", AiDevId);
        s32Ret = MI_AI_ERR_NOMEM;
    }
    else
    {
        DBG_INFO(4750, "Dev%d tmp buffer addr[%p].\n", AiDevId, _gastAiDevInfo[AiDevId].pu8TempBufAddr);
        memset(_gastAiDevInfo[AiDevId].pu8TempBufAddr, 0, u32TempBufSize);
    }

    DBG_INFO(4754, "Dev%d exit %s.\n", AiDevId, __func__);

    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_FreeTmpBuffer(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(4763, "Dev%d enter %s.\n", AiDevId, __func__);

    MI_AI_CHECK_DEVID(4765, AiDevId);

    if (NULL != _gastAiDevInfo[AiDevId].pu8TempBufAddr)
    {
        CamOsMemRelease(_gastAiDevInfo[AiDevId].pu8TempBufAddr);
        _gastAiDevInfo[AiDevId].pu8TempBufAddr = NULL;
        _gastAiDevInfo[AiDevId].u32TmpBufSize  = 0;
        DBG_INFO(4772, "free tmp buffer.\n");
    }

    DBG_INFO(4775, "Dev%d exit %s.\n", AiDevId, __func__);

    return s32Ret;
}

MI_BOOL _MI_AI_CheckChannelCount(MI_AUDIO_DEV AiDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_U8 u8AmicSupportChnCntMono[]                    = {1, 2};
    MI_U8 u8AmicSupportChnCntStereo[]                  = {1};
    MI_U8 u8DmicSupportChnCntMono[]                    = {1, 2, 4};
    MI_U8 u8DmicSupportChnCntStereo[]                  = {1, 2};
    MI_U8 u8NormalI2sSupportChnCntMono[]               = {2};
    MI_U8 u8NormalI2sSupportChnCntStereo[]             = {1};
    MI_U8 u8TdmI2sSupportChnCntMono[]                  = {2, 4, 8};
    MI_U8 u8TdmI2sSupportChnCntStereo[]                = {1, 2, 4};
    MI_U8 u8AllAdcSupportChnCntMono[]                  = {4};
    MI_U8 u8AllAdcSupportChnCntStereo[]                = {2};
    MI_U8 u8_4ChnAmicAnd4ChnDmicSupportChnCntMono[]    = {8};
    MI_U8 u8_4ChnAmicAnd4ChnDmicSupportChnCntStereo[]  = {4};

    MI_BOOL bFound    = FALSE;
    MI_U8 *u8pChnCnt  = NULL;
    MI_U8 u8ArraySize = 0;
    MI_U8 i           = 0;

    DBG_INFO(4856, "Dev%d enter %s.\n", AiDevId, __func__);
    DBG_INFO(4857, "Dev%d sound mode[%d] u32Chncnt[%d].\n", AiDevId, pstAttr->eSoundmode, pstAttr->u32ChnCnt);

    if (0 == pstAttr->u32ChnCnt)
    {
        return FALSE;
    }

    if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAttr->eSoundmode) || (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAttr->eSoundmode))
    {
        if ((0 == AiDevId) || (3 == AiDevId) || (4 == AiDevId))
        {
            u8pChnCnt   = u8AmicSupportChnCntMono;
            u8ArraySize = sizeof(u8AmicSupportChnCntMono) / sizeof(u8AmicSupportChnCntMono[0]);
        }
        else if ((1 == AiDevId) || (6 == AiDevId))
        {
            u8pChnCnt   = u8DmicSupportChnCntMono;
            u8ArraySize = sizeof(u8DmicSupportChnCntMono) / sizeof(u8DmicSupportChnCntMono[0]);
        }
        else if ((2 == AiDevId) || (7 == AiDevId))
        {
            if ((E_MI_AUDIO_MODE_I2S_MASTER == pstAttr->eWorkmode) || (E_MI_AUDIO_MODE_I2S_SLAVE == pstAttr->eWorkmode))
            {
                u8pChnCnt   = u8NormalI2sSupportChnCntMono;
                u8ArraySize = sizeof(u8NormalI2sSupportChnCntMono) / sizeof(u8NormalI2sSupportChnCntMono[0]);
            }
            else if ((E_MI_AUDIO_MODE_TDM_MASTER == pstAttr->eWorkmode) || (E_MI_AUDIO_MODE_TDM_SLAVE == pstAttr->eWorkmode))
            {
                u8pChnCnt   = u8TdmI2sSupportChnCntMono;
                u8ArraySize = sizeof(u8TdmI2sSupportChnCntMono) / sizeof(u8TdmI2sSupportChnCntMono[0]);
            }
        }
        else if (5 == AiDevId)
        {
            u8pChnCnt   = u8AllAdcSupportChnCntMono;
            u8ArraySize = sizeof(u8AllAdcSupportChnCntMono) / sizeof(u8AllAdcSupportChnCntMono[0]);
        }
        else if (8 == AiDevId)
        {
            u8pChnCnt   = u8_4ChnAmicAnd4ChnDmicSupportChnCntMono;
            u8ArraySize = sizeof(u8_4ChnAmicAnd4ChnDmicSupportChnCntMono) / sizeof(u8_4ChnAmicAnd4ChnDmicSupportChnCntMono[0]);
        }
    }
    else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAttr->eSoundmode)
    {
        if ((0 == AiDevId) || (3 == AiDevId) || (4 == AiDevId))
        {
            u8pChnCnt   = u8AmicSupportChnCntStereo;
            u8ArraySize = sizeof(u8AmicSupportChnCntStereo) / sizeof(u8AmicSupportChnCntStereo[0]);
        }
        else if ((1 == AiDevId) || (6 == AiDevId))
        {
            u8pChnCnt   = u8DmicSupportChnCntStereo;
            u8ArraySize = sizeof(u8DmicSupportChnCntStereo) / sizeof(u8DmicSupportChnCntStereo[0]);
        }
        else if ((2 == AiDevId) || (7 == AiDevId))
        {
            if ((E_MI_AUDIO_MODE_I2S_MASTER == pstAttr->eWorkmode) || (E_MI_AUDIO_MODE_I2S_SLAVE == pstAttr->eWorkmode))
            {
                u8pChnCnt   = u8NormalI2sSupportChnCntStereo;
                u8ArraySize = sizeof(u8NormalI2sSupportChnCntStereo) / sizeof(u8NormalI2sSupportChnCntStereo[0]);
            }
            else if ((E_MI_AUDIO_MODE_TDM_MASTER == pstAttr->eWorkmode) || (E_MI_AUDIO_MODE_TDM_SLAVE == pstAttr->eWorkmode))
            {
                u8pChnCnt   = u8TdmI2sSupportChnCntStereo;
                u8ArraySize = sizeof(u8TdmI2sSupportChnCntStereo) / sizeof(u8TdmI2sSupportChnCntStereo[0]);
            }
        }
        else if (5 == AiDevId)
        {
            u8pChnCnt   = u8AllAdcSupportChnCntStereo;
            u8ArraySize = sizeof(u8AllAdcSupportChnCntStereo) / sizeof(u8AllAdcSupportChnCntStereo[0]);
        }
        else if (8 == AiDevId)
        {
            u8pChnCnt   = u8_4ChnAmicAnd4ChnDmicSupportChnCntStereo;
            u8ArraySize = sizeof(u8_4ChnAmicAnd4ChnDmicSupportChnCntStereo) / sizeof(u8_4ChnAmicAnd4ChnDmicSupportChnCntStereo[0]);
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

    DBG_INFO(5254, "Dev%d exit %s.\n", AiDevId, __func__);
    return bFound;
}

MI_BOOL _MI_AI_DmicAttrCheck(MI_AUDIO_Attr_t *pstAttr)
{
    DBG_INFO(5260, "Dmic enter %s.\n", __func__);
    DBG_INFO(5261, "Dmic sample rate[%d].\n", pstAttr->eSamplerate);
    DBG_INFO(5271, "Dmic exit %s.\n", __func__);
    return TRUE;
}

MI_BOOL _MI_AI_I2sRxAttrCheck(MI_AUDIO_Attr_t *pstAttr)
{
    DBG_INFO(5277, "I2s Rx enter %s.\n", __func__);
    DBG_INFO(5278, "I2s Rx mode[%d] sample rate[%d].\n", pstAttr->eWorkmode, pstAttr->eSamplerate);
    if ((E_MI_AUDIO_MODE_I2S_MASTER != pstAttr->eWorkmode) && (E_MI_AUDIO_MODE_I2S_SLAVE != pstAttr->eWorkmode)
        && (E_MI_AUDIO_MODE_TDM_MASTER != pstAttr->eWorkmode) && (E_MI_AUDIO_MODE_TDM_SLAVE != pstAttr->eWorkmode))
    {
        DBG_ERR(5284, "Invalid I2S mode[%d]!!!\n", pstAttr->eWorkmode);
        return FALSE;
    }

    if ((E_MI_AUDIO_SAMPLE_RATE_8000 != pstAttr->eSamplerate) && (E_MI_AUDIO_SAMPLE_RATE_16000 != pstAttr->eSamplerate)
        && (E_MI_AUDIO_SAMPLE_RATE_32000 != pstAttr->eSamplerate) && (E_MI_AUDIO_SAMPLE_RATE_48000 != pstAttr->eSamplerate))
    {
        DBG_ERR(5293, "Invalid I2S sample rate[%d]!!!\n", pstAttr->eSamplerate);
        return FALSE;
    }

    if ((E_MI_AUDIO_MODE_TDM_MASTER == pstAttr->eWorkmode) || (E_MI_AUDIO_MODE_TDM_SLAVE == pstAttr->eWorkmode))
    {
        if ((4 != pstAttr->WorkModeSetting.stI2sConfig.u32TdmSlots) && (8 != pstAttr->WorkModeSetting.stI2sConfig.u32TdmSlots))
        {
            DBG_ERR(5315, "This chip only supports 4/8 Tdm slots.\n");
            return FALSE;
        }
    }

    if ((E_MI_AUDIO_BIT_WIDTH_16 != pstAttr->WorkModeSetting.stI2sConfig.eI2sBitWidth)
        && (E_MI_AUDIO_BIT_WIDTH_32 != pstAttr->WorkModeSetting.stI2sConfig.eI2sBitWidth))
    {
        DBG_ERR(5323, "This chip only supports 16/32 I2s bit width.\n");
        return FALSE;
    }

    DBG_INFO(5328, "I2s Rx exit %s.\n", __func__);
    return TRUE;
}

MI_S32 MI_AI_IMPL_SetPubAttr(MI_AUDIO_DEV AiDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(5351, "Dev%d enter %s.\n", AiDevId, __func__);

    MI_AI_CHECK_DEVID(5354, AiDevId);
    MI_AI_CHECK_POINTER(5355, pstAttr);

    DBG_INFO(5357, "Dev%d bitWidth enum[%d] sample rate[%d] sound mode[%d] I2s work mode[%d]\n\
        channel count[%d] ptNumPerFrm[%d] I2s bSyncClock[%d] I2s format enum[%d] Mclk enum[%d]\n\
        I2s Tdm slots[%d] I2s bitWidth enum[%d].\n",
             AiDevId, pstAttr->eBitwidth, pstAttr->eSamplerate, pstAttr->eSoundmode, pstAttr->eWorkmode, pstAttr->u32ChnCnt,
             pstAttr->u32PtNumPerFrm, pstAttr->WorkModeSetting.stI2sConfig.bSyncClock, pstAttr->WorkModeSetting.stI2sConfig.eFmt,
             pstAttr->WorkModeSetting.stI2sConfig.eMclk, pstAttr->WorkModeSetting.stI2sConfig.u32TdmSlots,
             pstAttr->WorkModeSetting.stI2sConfig.eI2sBitWidth);

    if (TRUE == _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(5371, "Dev%d has been enable!!!\n", AiDevId);
        return MI_AI_ERR_NOT_SUPPORT;
    }

    MI_AI_CHECK_SAMPLERATE(5375, pstAttr->eSamplerate);
    MI_AI_CHECK_BITWIDTH(5376, pstAttr->eBitwidth);

    if (0 == pstAttr->u32PtNumPerFrm)
    {
        DBG_ERR(5382, "Dev%d invalid PtNumPerFrm!!!\n", AiDevId);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }

    if ((1 == AiDevId) || (6 == AiDevId) || (8 == AiDevId))
    {
        if (FALSE == _MI_AI_DmicAttrCheck(pstAttr))
        {
            DBG_ERR(5395, "Dmic not support 48k sample rate!!!!\n");
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
    }

    if ((2 == AiDevId) || (7 == AiDevId))
    {
        if (FALSE == _MI_AI_I2sRxAttrCheck(pstAttr))
        {
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
    }

    if (FALSE == _MI_AI_CheckChannelCount(AiDevId, pstAttr))
    {
        DBG_ERR(5422, "Dev%d Invalid channel count!!!\n", AiDevId);
        if ((0 == AiDevId) || (3 == AiDevId) || (4 == AiDevId))
        {
            if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAttr->eSoundmode) || (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAttr->eSoundmode))
            {
                DBG_ERR(5616, "Amic/LineIn Mono/Queue mode only supports 1 or 2 channel(s)!!!\n");
            }
            else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAttr->eSoundmode)
            {
                DBG_ERR(5620, "Amic/LineIn Stereo mode only supports 1 channel!!!\n");
            }
        }
        else if ((1 == AiDevId) || (6 == AiDevId))
        {
            if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAttr->eSoundmode) || (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAttr->eSoundmode))
            {
                DBG_ERR(5628, "Dmic Mono/Queue mode only supports 1, 2 channel(s)!!!\n");
            }
            else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAttr->eSoundmode)
            {
                DBG_ERR(5632, "Dmic Stereo mode only supports 1 channel!!!\n");
            }
        }
        else if ((2 == AiDevId) || (7 == AiDevId))
        {
            if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAttr->eSoundmode) || (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAttr->eSoundmode))
            {
                if ((E_MI_AUDIO_MODE_I2S_MASTER == pstAttr->eWorkmode) || (E_MI_AUDIO_MODE_I2S_SLAVE == pstAttr->eWorkmode))
                {
                    DBG_ERR(5642, "Mono/Queue mode: Normal I2S only supports 2 channels!!!\n");
                }
                else if ((E_MI_AUDIO_MODE_TDM_MASTER == pstAttr->eWorkmode) || (E_MI_AUDIO_MODE_TDM_SLAVE == pstAttr->eWorkmode))
                {
                    DBG_ERR(5646, "Mono/Queue mode: Tdm I2S only supports 4 or 8 channels!!!\n");
                }
            }
            else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAttr->eSoundmode)
            {
                if ((E_MI_AUDIO_MODE_I2S_MASTER == pstAttr->eWorkmode) || (E_MI_AUDIO_MODE_I2S_SLAVE == pstAttr->eWorkmode))
                {
                    DBG_ERR(5653, "Stereo mode: Normal I2S only supports 1 channel!!!\n");
                }
                else if ((E_MI_AUDIO_MODE_TDM_MASTER == pstAttr->eWorkmode) || (E_MI_AUDIO_MODE_TDM_SLAVE == pstAttr->eWorkmode))
                {
                    DBG_ERR(5657, "Stereo mode: Tdm I2S only supports 2 or 4 channel!!!\n");
                }
            }
        }
        else if (5 == AiDevId)
        {
            if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAttr->eSoundmode) || (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAttr->eSoundmode))
            {
                DBG_ERR(5666, "Amic/LineIn Mono/Queue mode only supports 1,2,4 channel(s)!!!\n");
            }
            else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAttr->eSoundmode)
            {
                DBG_ERR(5670, "Amic/LineIn Stereo mode only supports 1.2 channel!!!\n");
            }
        }
        else if ((1 == AiDevId) || (6 == AiDevId) || (8 == AiDevId))
        {
            if ((E_MI_AUDIO_SOUND_MODE_MONO == pstAttr->eSoundmode) || (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAttr->eSoundmode))
            {
                DBG_ERR(5678, "4ChnAmic+4ChnDmic Mono/Queue mode only supports 8 channel(s)!!!\n");
            }
            else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAttr->eSoundmode)
            {
                DBG_ERR(5682, "4ChnAmic+4ChnDmic Stereo mode only supports 4 channel!!!\n");
            }
        }
        DBG_INFO(5800, "Dev%d exit %s.\n", AiDevId, __func__);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }

    _gastAiDevInfo[AiDevId].AiDevId     = AiDevId;
    _gastAiDevInfo[AiDevId].bDevAttrSet = TRUE;
    memcpy(&_gastAiDevInfo[AiDevId].stDevAttr, pstAttr, sizeof(MI_AUDIO_Attr_t));

    DBG_INFO(5808, "Dev%d exit %s.\n", AiDevId, __func__);

    return s32Ret;
}

MI_S32 MI_AI_IMPL_GetPubAttr(MI_AUDIO_DEV AiDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(5826, "Dev%d enter %s.\n", AiDevId, __func__);

    MI_AI_CHECK_DEVID(5829, AiDevId);
    MI_AI_CHECK_POINTER(5830, pstAttr);

    memcpy(pstAttr, &_gastAiDevInfo[AiDevId].stDevAttr, sizeof(MI_AUDIO_Attr_t));
    DBG_INFO(5833, "Dev%d exit %s.\n", AiDevId, __func__);

    return s32Ret;
}

MI_S32 MI_AI_IMPL_Enable(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnIdx;

    DBG_INFO(5852, "Dev%d enter %s.\n", AiDevId, __func__);

    MI_AI_CHECK_DEVID(5855, AiDevId);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevAttrSet)
    {
        DBG_ERR(5860, "Dev%d has not be set pub attribute.\n", AiDevId);
        return MI_AI_ERR_NOT_CONFIG;
    }

    if (TRUE == _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_INFO(5868, "Dev%d exit %s success.\n", AiDevId, __func__);
        return MI_SUCCESS;
    }

    CamOsMutexLock(&_gastAiDevInfo[AiDevId].stTmpBufLock);
    s32Ret = _MI_AI_IMPL_AllocTmpBuffer(AiDevId);
    CamOsMutexUnlock(&_gastAiDevInfo[AiDevId].stTmpBufLock);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(5878, "Dev%d alloc tmp buffer error!!!\n", AiDevId);
        goto ERROR_RETURN;
    }

    s32Ret = _MI_AI_CreateDevice(AiDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(5886, "Create Dev:%d failed\n", AiDevId);
        goto FREE_TMP_BUF;
    }
    else
    {
        DBG_INFO(5891, "Dev%d create device success.\n", AiDevId);
    }

    CamOsMutexLock(&_gastAiDevInfo[AiDevId].stDmaBufLock);
    s32Ret = _MI_AI_IMPL_AllocDmaBuffer(AiDevId);
    CamOsMutexUnlock(&_gastAiDevInfo[AiDevId].stDmaBufLock);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(5901, "Dev%d alloc Dma Buffer error.\n", AiDevId);
        goto DESTORY_DEVICE;
    }
    else
    {
        DBG_INFO(5906, "Dev%d alloc dma buffer success.\n", AiDevId);
    }

    CamOsMutexLock(&_gastAiDevInfo[AiDevId].stMhalLock);
    s32Ret = _MI_AI_IMPL_InitMhal(AiDevId);
    CamOsMutexUnlock(&_gastAiDevInfo[AiDevId].stMhalLock);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(5915, "Dev%d init mhal error!!!\n", AiDevId);
        goto FREE_DMA_BUF;
    }
    else
    {
        DBG_INFO(5920, "Dev%d init mhal success.\n", AiDevId);
    }

    s32Ret = _MI_AI_IMPL_InitTimer(AiDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(5926, "Dev%d init timer error!!!\n", AiDevId);
        goto DEINIT_MHAL;
    }
    else
    {
        DBG_INFO(5931, "Dev%d init timer success.\n", AiDevId);
    }

    _gastAiDevInfo[AiDevId].u32CurProcessChn = 0;
    _gastAiDevInfo[AiDevId].bInitAiPts       = FALSE;
    _gastAiDevInfo[AiDevId].bDevEnable       = TRUE;

    for (u32ChnIdx = 0; u32ChnIdx < _gastAiDevInfo[AiDevId].stDevAttr.u32ChnCnt; u32ChnIdx++)
    {
        _gastAiDevInfo[AiDevId].astChanInfo[u32ChnIdx].u64BufIndex = 0;
    }

    _gastAiDumpMhalChnInfo[AiDevId].bDumpMhalChnEnable = FALSE;
    _gastAiDumpInfo[AiDevId].bDumpEnable               = FALSE;

    DBG_INFO(5946, "Dev%d MI_AI IMPL Enable success. \n", AiDevId);
    DBG_INFO(5947, "Dev%d exit %s.\n", AiDevId, __func__);
    return MI_SUCCESS;

DEINIT_MHAL:
    s32Ret = _MI_AI_IMPL_DeinitMhal(AiDevId, FALSE);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(5954, "Dev%d deinit mhal error!!!\n", AiDevId);
    }
FREE_DMA_BUF:
    s32Ret = _MI_AI_IMPL_FreeDmaBuffer(AiDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(5960, "Dev%d free dma buffer error!!!\n", AiDevId);
    }
DESTORY_DEVICE:
    s32Ret = _MI_AI_DestroyDevice(AiDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(5966, "Dev%d destroy device error!!!\n", AiDevId);
    }
FREE_TMP_BUF:
    s32Ret = _MI_AI_IMPL_FreeTmpBuffer(AiDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(5972, "Dev%d free tmp buffer error!!!\n", AiDevId);
    }
    else
    {
        s32Ret = MI_AI_ERR_BUSY;
    }

ERROR_RETURN:
    DBG_INFO(5980, "Dev%d exit %s fail.\n", AiDevId, __func__);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_Disable(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32ChanlIdx;
    MI_U32 u32i;

    DBG_INFO(6002, "Dev%d enter %s.\n", AiDevId, __func__);

    MI_AI_CHECK_DEVID(6004, AiDevId);

    if (FALSE == _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_INFO(6008, "Dev%d exit %s.\n", AiDevId, __func__);
        return MI_SUCCESS;
    }

    for (s32ChanlIdx = 0; s32ChanlIdx < MI_AI_MAX_CHN_NUM; s32ChanlIdx++)
    {
        if (TRUE == _gastAiDevInfo[AiDevId].astChanInfo[s32ChanlIdx].bChanEnable)
        {
            DBG_ERR(6016, "Dev%d Chn%d is enable.\n", AiDevId, s32ChanlIdx);
            return MI_AI_ERR_BUSY;
        }
    }

    s32Ret = _MI_AI_IMPL_DeinitTimer(AiDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(6025, "Dev%d deinit timer error!!!\n", AiDevId);
    }
    else
    {
        DBG_INFO(6029, "Dev%d deinit timer success.\n", AiDevId);
    }

    CamOsMutexLock(&_gastAiDevInfo[AiDevId].stMhalLock);
    s32Ret = _MI_AI_IMPL_DeinitMhal(AiDevId, TRUE);
    CamOsMutexUnlock(&_gastAiDevInfo[AiDevId].stMhalLock);
    if (MI_SUCCESS == s32Ret)
    {
        _gastAiDevInfo[AiDevId].bInitStartPcmIn = FALSE;
        DBG_INFO(6039, "Dev%d deinit mhal success.\n", AiDevId);
    }
    else
    {
        DBG_ERR(6043, "Dev%d deinit mhal error.\n", AiDevId);
    }

    CamOsMutexLock(&_gastAiDevInfo[AiDevId].stDmaBufLock);
    s32Ret = _MI_AI_IMPL_FreeDmaBuffer(AiDevId);
    CamOsMutexUnlock(&_gastAiDevInfo[AiDevId].stDmaBufLock);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(6052, "Dev%d free dma buffer error.\n", AiDevId);
    }
    else
    {
        DBG_INFO(6056, "Dev%d free dma buffer success.\n", AiDevId);
    }

    CamOsMutexLock(&_gastAiDevInfo[AiDevId].stTmpBufLock);
    s32Ret = _MI_AI_IMPL_FreeTmpBuffer(AiDevId);
    CamOsMutexUnlock(&_gastAiDevInfo[AiDevId].stTmpBufLock);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(6065, "Dev%d free tmp buffer error.\n", AiDevId);
    }
    else
    {
        DBG_INFO(6069, "Dev%d free tmp buffer success.\n", AiDevId);
    }

    s32Ret = _MI_AI_DestroyDevice(AiDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(6076, "Dev%d destroy device error!!!\n", AiDevId);
    }
    else
    {
        DBG_INFO(6080, "Dev%d destroy device success.\n", AiDevId);
    }

    if (FALSE != _gastAiDumpInfo[AiDevId].bDumpEnable)
    {
        for (u32i = 0; u32i < MI_AI_MAX_CHN_NUM; u32i++)
        {
            if (NULL != _gastAiDumpInfo[AiDevId].astFile[u32i])
            {
                filp_close(_gastAiDumpInfo[AiDevId].astFile[u32i], NULL);
            }
        }
        _gastAiDumpInfo[AiDevId].u32Count     = 0;
        _gastAiDumpInfo[AiDevId].u32TotalSize = 0;
        _gastAiDumpInfo[AiDevId].bDumpEnable  = FALSE;
    }

    _gastAiDevInfo[AiDevId].bDevEnable      = FALSE;
    _gastAiDevInfo[AiDevId].bInitAiPts      = FALSE;
    _gastAiDevInfo[AiDevId].u64AiHwStartPts = 0;

    for (u32i = 0; u32i < _gastAiDevInfo[AiDevId].stDevAttr.u32ChnCnt; u32i++)
    {
        _gastAiDevInfo[AiDevId].astChanInfo[u32i].u64BufIndex = 0;
    }

    DBG_INFO(6111, "Dev%d exit %s.\n", AiDevId, __func__);

    return s32Ret;
}

MI_S32 MI_AI_IMPL_EnableChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(6129, "Dev%d Chn%d enter %s.\n", AiDevId, AiChn, __func__);

    MI_AI_CHECK_DEVID(6132, AiDevId);
    MI_AI_CHECK_CHNID(6133, AiDevId, AiChn);

    if ((E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode) && (0 != AiChn))
    {
        DBG_ERR(6139, "Dev%d Queue mode only support channel 0!!!\n", AiDevId);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(6145, "Dev%d has not been enabled.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE == _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_INFO(6152, "Dev%d Chn%d exit %s success.\n", AiDevId, AiChn, __func__);
        return MI_SUCCESS;
    }

    s32Ret = mi_sys_EnableChannel(_gastAiDevInfo[AiDevId].hDevSysHandle, AiChn);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(6160, "Dev%d Chn%d enable channel error.\n", AiDevId, AiChn);
        return s32Ret;
    }

    s32Ret = mi_sys_EnableOutputPort(_gastAiDevInfo[AiDevId].hDevSysHandle, AiChn, 0, 0);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(6167, "MI AI device %d fail to enable output port.\n", AiDevId);
        return s32Ret;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable        = TRUE;
    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].s32ChnId           = AiChn;
    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].u32ReadTotalFrmCnt = 0;
    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].u64BufIndex        = 0;

    DBG_INFO(6176, "MI_AI Enable chn success. \n");
    DBG_INFO(6177, "Dev%d Chn%d exit %s.\n", AiDevId, AiChn, __func__);

    return s32Ret;
}

MI_S32 MI_AI_IMPL_DisableChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(6195, "Dev%d Chn%d Enter %s.\n", AiDevId, AiChn, __func__);

    MI_AI_CHECK_DEVID(6197, AiDevId);
    MI_AI_CHECK_CHNID(6198, AiDevId, AiChn);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(6202, "Dev%d has not been enabled.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (FALSE == _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable)
    {
        DBG_ERR(6208, "Dev%d Chn%d has not been enabled.\n", AiDevId, AiChn);
        return MI_SUCCESS;
    }

    s32Ret = mi_sys_DisableChannel(_gastAiDevInfo[AiDevId].hDevSysHandle, AiChn);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(6215, "Dev%d Chn%d disable channel error.\n", AiDevId, AiChn);
        return s32Ret;
    }

    s32Ret = mi_sys_DisableOutputPort(_gastAiDevInfo[AiDevId].hDevSysHandle, AiChn, 0, 0);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(6222, "Dev%d Chn%d disable output port error.\n", AiDevId, AiChn);
        return s32Ret;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bChanEnable = FALSE;
    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].u64BufIndex = 0;

    DBG_INFO(6228, "Dev%d Chn%d exit %s.\n", AiDevId, AiChn, __func__);

    return s32Ret;
}

MI_S32 MI_AI_IMPL_SetChnParam(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret    = MI_SUCCESS;
    MI_U32 u32ChnIdx = 0, u32ChnStart = 0, u32ChnEnd = 0;

    DBG_INFO(6247, "Dev%d Chn%d enter %s.\n", AiDevId, AiChn, __func__);

    MI_AI_CHECK_DEVID(6250, AiDevId);
    MI_AI_CHECK_CHNID(6251, AiDevId, AiChn);
    MI_AI_CHECK_POINTER(6252, pstChnParam);

    DBG_INFO(6254, "Dev%d Chn%d bEnableGainSet[%d]", AiDevId, AiChn, pstChnParam->stChnGain.bEnableGainSet,
             pstChnParam->stChnGain.s16FrontGain, pstChnParam->stChnGain.s16RearGain);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(6261, "Dev%d has not been enabled.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if (TRUE == pstChnParam->stChnGain.bEnableGainSet)
    {
        if ((E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
            || (E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode))
        {
            u32ChnStart = AiChn;
            u32ChnEnd   = u32ChnStart + 1;
        }
        else if (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
        {
            u32ChnStart = AiChn * 2;
            u32ChnEnd   = u32ChnStart + 2;
        }

        if ((0 == AiDevId) || (4 == AiDevId) || (5 == AiDevId))
        {
            if ((pstChnParam->stChnGain.s16FrontGain < 0) || (pstChnParam->stChnGain.s16FrontGain > 21))
            {
                DBG_ERR(6591, "Dev%d Chn%d illegal front gain[%d], only support [0,21]", AiDevId, AiChn,
                        pstChnParam->stChnGain.s16FrontGain);
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
            if ((pstChnParam->stChnGain.s16RearGain < -60) || (pstChnParam->stChnGain.s16RearGain > 30))
            {
                DBG_ERR(6598, "Dev%d Chn%d illegal rear gain[%d], only support [-60,30]dB", AiDevId, AiChn,
                        pstChnParam->stChnGain.s16RearGain);
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
            for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
            {
                s32Ret = MHAL_AUDIO_SetAdcGain(AiDevId, pstChnParam->stChnGain.s16FrontGain, u32ChnIdx);
                s32Ret |= MHAL_AUDIO_SetGainIn(AiDevId, pstChnParam->stChnGain.s16RearGain, u32ChnIdx);
            }
        }
        else if ((1 == AiDevId) || (6 == AiDevId))
        {
            if ((pstChnParam->stChnGain.s16FrontGain < 0) || (pstChnParam->stChnGain.s16FrontGain > 4))
            {
                DBG_ERR(6616, "Dev%d Chn%d illegal front gain[%d], only support [0,4]", AiDevId, AiChn,
                        pstChnParam->stChnGain.s16FrontGain);
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
            for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
            {
                s32Ret = MHAL_AUDIO_SetDmicGain(AiDevId, pstChnParam->stChnGain.s16FrontGain, u32ChnIdx);
            }
        }
        else if ((2 == AiDevId) || (7 == AiDevId))
        {
        }
        else if (3 == AiDevId)
        {
            if ((pstChnParam->stChnGain.s16FrontGain < 0) || (pstChnParam->stChnGain.s16FrontGain > 7))
            {
                DBG_ERR(6636, "Dev%d Chn%d illegal front gain[%d], only support [0,7]", AiDevId, AiChn,
                        pstChnParam->stChnGain.s16FrontGain);
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
            if ((pstChnParam->stChnGain.s16RearGain < -60) || (pstChnParam->stChnGain.s16RearGain > 30))
            {
                DBG_ERR(6643, "Dev%d Chn%d illegal rear gain[%d], only support [-60,30]dB", AiDevId, AiChn,
                        pstChnParam->stChnGain.s16RearGain);
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
            for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
            {
                s32Ret = MHAL_AUDIO_SetAdcGain(AiDevId, pstChnParam->stChnGain.s16FrontGain, u32ChnIdx);
                s32Ret |= MHAL_AUDIO_SetGainIn(AiDevId, pstChnParam->stChnGain.s16RearGain, u32ChnIdx);
            }
        }
        else if (8 == AiDevId)
        {
            for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
            {
                if (u32ChnIdx < 4)
                {
                    if ((pstChnParam->stChnGain.s16FrontGain < 0) || (pstChnParam->stChnGain.s16FrontGain > 21))
                    {
                        DBG_ERR(6665, "Dev%d phy Chn%d illegal front gain[%d], only support [0,21]", AiDevId, u32ChnIdx,
                                pstChnParam->stChnGain.s16FrontGain);
                        return MI_AI_ERR_ILLEGAL_PARAM;
                    }
                    if ((pstChnParam->stChnGain.s16RearGain < -60) || (pstChnParam->stChnGain.s16RearGain > 30))
                    {
                        DBG_ERR(6672, "Dev%d phy Chn%d illegal rear gain[%d], only support [-60,30]dB", AiDevId, u32ChnIdx,
                                pstChnParam->stChnGain.s16RearGain);
                        return MI_AI_ERR_ILLEGAL_PARAM;
                    }
                }
                else if (u32ChnIdx < 8)
                {
                    if ((pstChnParam->stChnGain.s16FrontGain < 0) || (pstChnParam->stChnGain.s16FrontGain > 4))
                    {
                        DBG_ERR(6681, "Dev%d phy Chn%d illegal front gain[%d], only support [0,4]", AiDevId, u32ChnIdx,
                                pstChnParam->stChnGain.s16FrontGain);
                        return MI_AI_ERR_ILLEGAL_PARAM;
                    }
                }
            }

            for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
            {
                if (u32ChnIdx < 4)
                {
                    s32Ret = MHAL_AUDIO_SetAdcGain(AiDevId, pstChnParam->stChnGain.s16FrontGain, u32ChnIdx);
                    s32Ret |= MHAL_AUDIO_SetGainIn(AiDevId, pstChnParam->stChnGain.s16RearGain, u32ChnIdx);
                }
                else if (u32ChnIdx < 8)
                {
                    s32Ret = MHAL_AUDIO_SetDmicGain(AiDevId, pstChnParam->stChnGain.s16FrontGain, u32ChnIdx - 4);
                }
            }
        }

        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(6785, "Dev%d Chn%d failed to set gain!!!\n", AiDevId, AiChn);
            return MI_AI_ERR_BUSY;
        }
        else
        {
            DBG_INFO(6790, "Dev%d Chn%d set gain success!!!\n", AiDevId, AiChn);
            _gastAiDevInfo[AiDevId].astChanInfo[u32ChnStart].stChnParam.stChnGain.bEnableGainSet =
                pstChnParam->stChnGain.bEnableGainSet;
            _gastAiDevInfo[AiDevId].astChanInfo[u32ChnStart].stChnParam.stChnGain.s16FrontGain = pstChnParam->stChnGain.s16FrontGain;
            _gastAiDevInfo[AiDevId].astChanInfo[u32ChnStart].stChnParam.stChnGain.s16RearGain  = pstChnParam->stChnGain.s16RearGain;
        }
    }

    DBG_INFO(6800, "Dev%d Chn%d exit %s.\n", AiDevId, AiChn, __func__);

    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_GetChnParam(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret    = MI_SUCCESS;
    MI_U32 u32ChnIdx = 0;

    DBG_INFO(6820, "Dev%d Chn%d enter %s.\n", AiDevId, AiChn, __func__);

    MI_AI_CHECK_DEVID(6823, AiDevId);
    MI_AI_CHECK_CHNID(6824, AiDevId, AiChn);
    MI_AI_CHECK_POINTER(6825, pstChnParam);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(6829, "Dev%d has not been enabled.\n", AiDevId);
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

    memcpy(pstChnParam, &_gastAiDevInfo[AiDevId].astChanInfo[u32ChnIdx].stChnParam, sizeof(MI_AI_ChnParam_t));

    DBG_INFO(6846, "Dev%d Chn%d exit %s.\n", AiDevId, AiChn, __func__);

    return s32Ret;
}

MI_S32 MI_AI_IMPL_ClrPubAttr(MI_AUDIO_DEV AiDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(6862, "Dev%d enter %s.\n", AiDevId, __func__);

    MI_AI_CHECK_DEVID(6864, AiDevId);

    if (FALSE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(6869, "Dev%d has been enable.\n", AiDevId);
        return MI_AI_ERR_BUSY;
    }

    _gastAiDevInfo[AiDevId].bDevAttrSet = FALSE;
    memset(&_gastAiDevInfo[AiDevId].stDevAttr, 0, sizeof(MI_AUDIO_Attr_t));

    DBG_INFO(6876, "Dev%d exit %s.\n", AiDevId, __func__);

    return s32Ret;
}

MI_S32 MI_AI_IMPL_SetVqeVolume(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 s32VolumeDb)
{
    MI_S32 s32Ret    = MI_SUCCESS;
    MI_U32 u32ChnIdx = 0, u32ChnStart = 0, u32ChnEnd = 0;

    DBG_INFO(6886, "Dev%d Chn%d enter %s.\n", AiDevId, AiChn, __func__);
    DBG_INFO(6887, "Dev%d Chn%d volume[%d].\n", AiDevId, AiChn, s32VolumeDb);

    MI_AI_CHECK_DEVID(6889, AiDevId);
    MI_AI_CHECK_CHNID(6890, AiDevId, AiChn);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(6894, "Dev%d has not been enable.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    if ((E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
        || (E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode))
    {
        u32ChnStart = AiChn;
        u32ChnEnd   = u32ChnStart + 1;
    }
    else if (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
    {
        u32ChnStart = AiChn * 2;
        u32ChnEnd   = u32ChnStart + 2;
    }

    if ((0 == AiDevId) || (4 == AiDevId) || (5 == AiDevId))
    {
        if ((s32VolumeDb < 0) || (s32VolumeDb > 21))
        {
            DBG_ERR(7143, "Dev%d Chn%d illegal front gain[%d], only support [0,21]", AiDevId, AiChn, s32VolumeDb);
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
        for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
        {
            s32Ret = MHAL_AUDIO_SetAdcGain(AiDevId, s32VolumeDb, u32ChnIdx);
        }
    }
    else if ((1 == AiDevId) || (6 == AiDevId))
    {
        if ((s32VolumeDb < 0) || (s32VolumeDb > 4))
        {
            DBG_ERR(7158, "Dev%d Chn%d illegal front gain[%d], only support [0,4]", AiDevId, AiChn, s32VolumeDb);
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
        for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
        {
            s32Ret = MHAL_AUDIO_SetDmicGain(AiDevId, s32VolumeDb, u32ChnIdx);
        }
    }
    else if ((2 == AiDevId) || (7 == AiDevId))
    {
    }
    else if (3 == AiDevId)
    {
        if ((s32VolumeDb < 0) || (s32VolumeDb > 7))
        {
            DBG_ERR(7178, "Dev%d Chn%d illegal front gain[%d], only support [0,7]", AiDevId, AiChn, s32VolumeDb);
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
        for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
        {
            s32Ret = MHAL_AUDIO_SetAdcGain(AiDevId, s32VolumeDb, u32ChnIdx);
        }
    }
    else if (8 == AiDevId)
    {
        for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
        {
            if (u32ChnIdx < 4)
            {
                if ((s32VolumeDb < 0) || (s32VolumeDb > 21))
                {
                    DBG_ERR(7197, "Dev%d Phy Chn%d illegal front gain[%d], only support [0,21]", AiDevId, u32ChnIdx, s32VolumeDb);
                    return MI_AI_ERR_ILLEGAL_PARAM;
                }
            }
            else if (u32ChnIdx < 8)
            {
                if ((s32VolumeDb < 0) || (s32VolumeDb > 4))
                {
                    DBG_ERR(7206, "Dev%d Phy Chn%d illegal front gain[%d], only support [0,4]", AiDevId, u32ChnIdx, s32VolumeDb);
                    return MI_AI_ERR_ILLEGAL_PARAM;
                }
            }
        }

        for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
        {
            if (u32ChnIdx < 4)
            {
                s32Ret = MHAL_AUDIO_SetAdcGain(AiDevId, s32VolumeDb, u32ChnIdx);
            }
            else if (u32ChnIdx < 8)
            {
                for (u32ChnIdx = u32ChnStart; u32ChnIdx < u32ChnEnd; u32ChnIdx++)
                {
                    s32Ret = MHAL_AUDIO_SetDmicGain(AiDevId, s32VolumeDb, u32ChnIdx - 4);
                }
            }
        }
    }

    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(7290, "Dev%d Chn%d failed to set gain!!!\n", AiDevId, AiChn);
        return MI_AI_ERR_BUSY;
    }
    else
    {
        DBG_INFO(7295, "Dev%d Chn%d set gain success!!!\n", AiDevId, AiChn);
        _gastAiDevInfo[AiDevId].astChanInfo[AiChn].stChnParam.stChnGain.s16FrontGain = s32VolumeDb;
    }

    DBG_INFO(7299, "Dev%d Chn%d exit %s.\n", AiDevId, AiChn, __func__);

    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_GetVqeVolume(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 *ps32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(7308, "Dev%d Chn%d enter %s.\n", AiDevId, AiChn, __func__);

    MI_AI_CHECK_DEVID(7310, AiDevId);
    MI_AI_CHECK_CHNID(7311, AiDevId, AiChn);
    MI_AI_CHECK_POINTER(7312, ps32VolumeDb);

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(7316, "Dev%d has not been enable.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    *ps32VolumeDb = _gastAiDevInfo[AiDevId].astChanInfo[AiChn].stChnParam.stChnGain.s16FrontGain;

    DBG_INFO(7322, "Dev%d Chn%d exit %s.\n", AiDevId, AiChn, __func__);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_SetExtAecChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_CHN AiAecSndChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(7330, "Dev%d Chn%d enter %s.\n", AiDevId, AiChn, __func__);
    DBG_INFO(7331, "Dev%d Chn%d  AecExtChn[%d].\n", AiDevId, AiChn, AiAecSndChn);

    MI_AI_CHECK_DEVID(7333, AiDevId);

    if (E_MI_AUDIO_SOUND_MODE_MONO != _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
    {
        DBG_ERR(7337, "Dev%d Chn%d ext Aec function only support mono mode!\n", AiDevId, AiChn);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }

    MI_AI_CHECK_CHNID(7341, AiDevId, AiChn);
    MI_AI_CHECK_CHNID(7342, AiDevId, AiAecSndChn);

    if (AiChn == AiAecSndChn)
    {
        DBG_ERR(7346, "Dev%d mic Chn[%d] and external reference Chn[%d] is a same channel.\n", AiDevId, AiChn, AiAecSndChn);
    }

    if (TRUE != _gastAiDevInfo[AiDevId].bDevEnable)
    {
        DBG_ERR(7351, "Dev%d has not been enable.\n", AiDevId);
        return MI_AI_ERR_NOT_ENABLED;
    }

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].stAiExtAecAttr.bEnableExtAec = TRUE;
    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].stAiExtAecAttr.AiAecSndChn   = AiAecSndChn;
    _gastAiDevInfo[AiDevId].astChanInfo[AiAecSndChn].bExtAecSndChn          = TRUE;

    DBG_INFO(7359, "Dev%d Chn%d exit %s.\n", AiDevId, AiChn, __func__);

    return s32Ret;
}

MI_S32 MI_AI_IMPL_GetChipDevNum(MI_U8 *pu8ChipDevNum)
{
    MI_S32 s32Ret = MI_SUCCESS;
    DBG_INFO(7372, "enter %s.\n", __func__);
    *pu8ChipDevNum = MI_AI_MAX_DEV_NUM;
    DBG_INFO(7374, "exit %s.\n", __func__);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_MuteChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_BOOL bMute)
{
    MI_S32 s32Ret = MI_SUCCESS;
    DBG_INFO(7388, "Dev%d Chn%d enter %s.\n", AiDevId, AiChn, __func__);
    DBG_INFO(7389, "Dev%d Chn%d bMute[%d].\n", AiDevId, AiChn, bMute);

    MI_AI_CHECK_DEVID(7391, AiDevId);
    MI_AI_CHECK_CHNID(7392, AiDevId, AiChn);

    _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bMute = bMute;
    DBG_INFO(7395, "Dev%d Chn%d exit %s.\n", AiDevId, AiChn, __func__);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_GetChnMuteStatus(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_BOOL *pbMute)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(7410, "Dev%d Chn%d enter %s.\n", AiDevId, AiChn, __func__);

    MI_AI_CHECK_DEVID(7412, AiDevId);
    MI_AI_CHECK_CHNID(7413, AiDevId, AiChn);
    MI_AI_CHECK_POINTER(7414, pbMute);

    *pbMute = _gastAiDevInfo[AiDevId].astChanInfo[AiChn].bMute;

    DBG_INFO(7418, "Dev%d Chn%d exit %s.\n", AiDevId, AiChn, __func__);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_GetChnDataInfo(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_U32 *pu32MicDataChnCnt, MI_U32 *pu32SrcDataChnCnt)
{
    MI_U32 u32ChnCnt = 0;

    MI_AI_CHECK_DEVID(7434, AiDevId);
    MI_AI_CHECK_CHNID(7435, AiDevId, AiChn);
    MI_AI_CHECK_POINTER(7436, pu32MicDataChnCnt);
    MI_AI_CHECK_POINTER(7437, pu32SrcDataChnCnt);

    if (E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
    {
        *pu32MicDataChnCnt = 1;
        u32ChnCnt          = _gastAiDevInfo[AiDevId].stDevAttr.u32ChnCnt;
    }
    else if (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
    {
        *pu32MicDataChnCnt = 2;
        u32ChnCnt          = _gastAiDevInfo[AiDevId].stDevAttr.u32ChnCnt * 2;
    }
    else if (E_MI_AUDIO_SOUND_MODE_QUEUE == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
    {
        *pu32MicDataChnCnt = _gastAiDevInfo[AiDevId].stDevAttr.u32ChnCnt;
        u32ChnCnt          = _gastAiDevInfo[AiDevId].stDevAttr.u32ChnCnt;
    }

    if ((E_MI_AUDIO_SOUND_MODE_MONO == _gastAiDevInfo[AiDevId].stDevAttr.eSoundmode)
        && _gastAiDevInfo[AiDevId].astChanInfo[AiChn].stAiExtAecAttr.bEnableExtAec)
    {
        *pu32SrcDataChnCnt = 1;
        return MI_SUCCESS;
    }

    if ((0 == AiDevId) || (3 == AiDevId) || (4 == AiDevId) || (5 == AiDevId))
    {
        switch (u32ChnCnt)
        {
            case 1:
                *pu32SrcDataChnCnt = 1;
                break;
            case 2:
            case 4:
                *pu32SrcDataChnCnt = 2;
                break;
            default:
                break;
        }
    }
    else if ((1 == AiDevId) || (6 == AiDevId))
    {
        switch (u32ChnCnt)
        {
            case 1:
                *pu32SrcDataChnCnt = 1;
                break;
            case 2:
            case 4:
                *pu32SrcDataChnCnt = 2;
                break;
            default:
                break;
        }
    }
    else if ((2 == AiDevId) || (7 == AiDevId))
    {
        switch (u32ChnCnt)
        {
            case 2:
            case 4:
            case 8:
                *pu32SrcDataChnCnt = 0;
                break;
            default:
                break;
        }
    }
    else if (8 == AiDevId)
    {
        if (8 == u32ChnCnt)
        {
            *pu32SrcDataChnCnt = 0;
        }
    }
    else
    {
        DBG_ERR(7672, "Unknown device id!!!\n");
    }

    return MI_SUCCESS;
}
