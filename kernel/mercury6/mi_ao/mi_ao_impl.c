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
#include "mi_ao_datatype_internal.h"
#include "mi_ao_impl.h"

#define MI_AO_CHECK_DEVID(line, AoDevId)                                                                                 \
    if ((AoDevId) < 0 || (AoDevId) >= MI_AO_MAX_DEV_NUM)                                                                 \
    {                                                                                                                    \
        DBG_ERR(line, "AoDevId is invalid! AoDevId = %u.\n", AoDevId);                                                   \
        return MI_AO_ERR_INVALID_DEVID;                                                                                  \
    }

#define MI_AO_CHECK_CHNID(line, AoChn)                                                                                   \
    if ((AoChn) < 0 || (AoChn) >= MI_AO_MAX_CHN_NUM)                                                                     \
    {                                                                                                                    \
        DBG_ERR(line, "Aochn is invalid! Aochn = %u.\n", AoChn);                                                         \
        return MI_AO_ERR_INVALID_CHNID;                                                                                  \
    }

#define MI_AO_CHECK_POINTER(line, ptr)                                                                                   \
    if (NULL == (ptr))                                                                                                   \
    {                                                                                                                    \
        DBG_ERR(line, "Invalid parameter! NULL pointer.\n");                                                             \
        return MI_AO_ERR_NULL_PTR;                                                                                       \
    }

#define MI_AO_CHECK_BITWIDTH(line, eBitwidth)                                                                            \
    if (E_MI_AUDIO_BIT_WIDTH_16 != (eBitwidth))                                                                          \
    {                                                                                                                    \
        DBG_ERR(line, "Bit width is illegal!\n");                                                                        \
        return MI_AO_ERR_ILLEGAL_PARAM;                                                                                  \
    }

#define MI_AO_CHECK_SAMPLERATE(line, eSamplerate)                                                                        \
    if ((E_MI_AUDIO_SAMPLE_RATE_8000 != (eSamplerate)) && (E_MI_AUDIO_SAMPLE_RATE_11025 != (eSamplerate))                \
        && (E_MI_AUDIO_SAMPLE_RATE_12000 != (eSamplerate)) && (E_MI_AUDIO_SAMPLE_RATE_16000 != (eSamplerate))            \
        && (E_MI_AUDIO_SAMPLE_RATE_22050 != (eSamplerate)) && (E_MI_AUDIO_SAMPLE_RATE_24000 != (eSamplerate))            \
        && (E_MI_AUDIO_SAMPLE_RATE_32000 != (eSamplerate)) && (E_MI_AUDIO_SAMPLE_RATE_44100 != (eSamplerate))            \
        && (E_MI_AUDIO_SAMPLE_RATE_48000 != (eSamplerate)))                                                              \
    {                                                                                                                    \
        DBG_ERR(line, "Sample Rate is illegal = %u.\n", eSamplerate);                                                    \
        return MI_AO_ERR_ILLEGAL_PARAM;                                                                                  \
    }

#define MI_AO_TRANS_BITWIDTH_TO_BYTE(line, eBitwidth, u32Byte)                                                           \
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
                DBG_ERR(line, "BitWidth is illegal = %u.\n", eBitwidth);                                                 \
                break;                                                                                                   \
        }                                                                                                                \
    } while (0)

#define MI_AO_CHECK_XRUN(line, AoutDevId)                                                                                \
    do                                                                                                                   \
    {                                                                                                                    \
        bXrun = MHAL_AUDIO_IsPcmOutXrun(AoutDevId);                                                                      \
        if (TRUE == bXrun)                                                                                               \
        {                                                                                                                \
            DBG_WRN(line, "Device %d is empty !\n", AoDevId);                                                            \
            *pu32StartWriteSize        = 0;                                                                              \
            pstAoDevInfo->bStartPcmOut = FALSE;                                                                          \
        }                                                                                                                \
    } while (0)

#define MI_AO_START_RETRY_TIMES 3
#define MI_AO_WRITE_RETRY_TIMES 10

int DmaBufferSize = 0;
module_param(DmaBufferSize, int, 0644);

static CamOsAtomic_t stAoRefCount;

static _MI_AO_DevInfo_t *_gastAoDevInfo;

static _MI_AO_TimerInfo_t   _gastAoTimerInfo[MI_AO_MAX_DEV_NUM];
static _MI_AO_DumpPcmInfo_t _gastAoDumpPcmInfo[MI_AO_MAX_DEV_NUM];

extern struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);

void _MI_AO_IMPL_InitGlobalData(void)
{
    if (NULL == _gastAoDevInfo)
    {
        _gastAoDevInfo = (_MI_AO_DevInfo_t *)CamOsMemAlloc(sizeof(_MI_AO_DevInfo_t) * MI_AO_MAX_DEV_NUM);
        BUG_ON(NULL == _gastAoDevInfo);
        memset(_gastAoDevInfo, 0, sizeof(_MI_AO_DevInfo_t) * MI_AO_MAX_DEV_NUM);
    }
}

static MI_S32 _MI_AO_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bSyncClock;
    _MI_AO_DevInfo_t *pstAoDevInfo = (_MI_AO_DevInfo_t *)pUsrData;
    MI_U8 szWorkMode[15]           = "\0";
    MI_U8 szBitWidth[15]           = "\0";
    MI_U8 szSoundMode[15]          = "\0";
    MI_U8 szI2sFmt[15]             = {0};
    MI_U8 szI2sMclk[15]            = "\0";
    MI_U8 sZDevName[15]            = "\0";
    MI_U32 u32AttrSampleRate       = pstAoDevInfo->stDevAttr.eSamplerate;
    MI_S32 *ps32VolumeDb           = pstAoDevInfo->s32VolumeDb;
    MI_U32 u32PtNumPerFrm          = pstAoDevInfo->stDevAttr.u32PtNumPerFrm;
    MI_BOOL bStartPcmOut           = pstAoDevInfo->bStartPcmOut;
    MI_U32 u32ChnCnt               = _gastAoDevInfo[u32DevId].stDevAttr.u32ChnCnt;
    MI_U32 u32WriteTotalFrmCnt     = pstAoDevInfo->u32WriteTotalFrmCnt;
    MI_U32 u32TotalSize            = pstAoDevInfo->u64GetTotalSize;
    MI_U32 u32TdmSlots;
    MI_U8 u8I2sBitWidth[15] = "\0";

    DBG_INFO(347, "Dev%d enter %s.\n", u32DevId, __func__);

    switch (u32DevId)
    {
        case 0:
            strcpy(sZDevName, "DAC0/1");
            break;
        case 1:
            strcpy(sZDevName, "I2sTx");
            break;
        case 2:
            strcpy(sZDevName, "DAC0");
            break;
        case 3:
            strcpy(sZDevName, "DAC1");
            break;
        case 4:
            strcpy(sZDevName, "HDMI + Lineout");
            break;
        case 5:
            strcpy(sZDevName, "HDMI");
            break;
        default:
            strcpy(sZDevName, "default");
            break;
    }

    switch (pstAoDevInfo->stDevAttr.WorkModeSetting.stI2sConfig.eFmt)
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

    switch (pstAoDevInfo->stDevAttr.WorkModeSetting.stI2sConfig.eMclk)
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

    bSyncClock  = pstAoDevInfo->stDevAttr.WorkModeSetting.stI2sConfig.bSyncClock;
    u32TdmSlots = pstAoDevInfo->stDevAttr.WorkModeSetting.stI2sConfig.u32TdmSlots;

    switch (pstAoDevInfo->stDevAttr.eWorkmode)
    {
        case E_MI_AUDIO_MODE_I2S_MASTER:
            strcpy(szWorkMode, "i2s-mas");
            break;
        case E_MI_AUDIO_MODE_I2S_SLAVE:
            strcpy(szWorkMode, "i2s-sla");
            break;
        case E_MI_AUDIO_MODE_TDM_MASTER:
            strcpy(szWorkMode, "tdm-mas");
            break;
        case E_MI_AUDIO_MODE_TDM_SLAVE:
            strcpy(szWorkMode, "tdm-sla");
            break;
        default:
            strcpy(szWorkMode, "not-set");
            break;
    }

    switch (pstAoDevInfo->stDevAttr.WorkModeSetting.stI2sConfig.eI2sBitWidth)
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

    if (E_MI_AUDIO_BIT_WIDTH_16 == pstAoDevInfo->stDevAttr.eBitwidth)
    {
        strcpy(szBitWidth, "16bit");
    }
    else if (E_MI_AUDIO_BIT_WIDTH_24 == pstAoDevInfo->stDevAttr.eBitwidth)
    {
        strcpy(szBitWidth, "24bit");
    }
    else if (E_MI_AUDIO_BIT_WIDTH_32 == pstAoDevInfo->stDevAttr.eBitwidth)
    {
        strcpy(szBitWidth, "32bit");
    }
    else
    {
        strcpy(szBitWidth, "not-set");
    }

    if (E_MI_AUDIO_SOUND_MODE_MONO == pstAoDevInfo->stDevAttr.eSoundmode)
    {
        strcpy(szSoundMode, "mono");
    }
    else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAoDevInfo->stDevAttr.eSoundmode)
    {
        strcpy(szSoundMode, "stereo");
    }
    else
    {
        strcpy(szSoundMode, "not-set");
    }

    handle.OnPrintOut(handle, "\n======================================Private AO%d Info ======================================\n",
                      u32DevId);
    handle.OnPrintOut(handle, "-----Start AO Dev%d Attr------------------------------------------------------------------------\n\n",
                      u32DevId);
    handle.OnPrintOut(handle, "AoDev         SampR  BitWidth  SondMod  PtNumPerFrm  VolumeDb\n");
    handle.OnPrintOut(handle, "%-12s  %-5d  %-8s  %-7s  %-11d  (%-4d,%-4d)\n\n", sZDevName, u32AttrSampleRate, szBitWidth, szSoundMode,
                      u32PtNumPerFrm, ps32VolumeDb[0], ps32VolumeDb[1]);
    handle.OnPrintOut(handle, "bStartPcmOut  ChnCnt  TotalFrmCnt  TotalSize\n");
    handle.OnPrintOut(handle, "%-12d  %-6d  %-11d  %-9d\n\n", bStartPcmOut, u32ChnCnt, u32WriteTotalFrmCnt, u32TotalSize);
    handle.OnPrintOut(handle, "I2sMode  I2sMclk    I2sFmt  bI2sSync   TdmSlots   I2sBitWidth\n");
    handle.OnPrintOut(handle, "%-7s  %-7s  %-8s  %-8d   %-8d   %-11s\n\n", szWorkMode, szI2sMclk, szI2sFmt, bSyncClock, u32TdmSlots,
                      u8I2sBitWidth);
    handle.OnPrintOut(handle, "-----End AO Dev%d Attr--------------------------------------------------------------------------\n\n",
                      u32DevId);
    handle.OnPrintOut(handle, "\n\n");

    DBG_INFO(566, "Dev%d exit %s.\n", u32DevId, __func__);

    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret                  = MI_SUCCESS;
    _MI_AO_DevInfo_t *pstAoDevInfo = (_MI_AO_DevInfo_t *)pUsrData;
    _MI_AO_ChanInfo_t *pstChanInfo;
    _MI_AO_IMPL_QueueInfo_t *pstAoUsrQueueInfo;
    MI_U64 u64RunTime;
    CamOsTimespec_t stAoHwCurrentTime;
    MI_U8 sZDevName[15] = "\0";
    MI_U32 u32ChnIdx, u32ChnCnt;
    MI_BOOL bMuteEnable;

    DBG_INFO(585, "Dev%d enter %s.\n", u32DevId, __func__);

    memset(sZDevName, 0, sizeof(sZDevName));
    switch (u32DevId)
    {
        case 0:
            strcpy(sZDevName, "DAC0/1");
            break;
        case 1:
            strcpy(sZDevName, "I2sTx");
            break;
        case 2:
            strcpy(sZDevName, "DAC0");
            break;
        case 3:
            strcpy(sZDevName, "DAC1");
            break;
        case 4:
            strcpy(sZDevName, "HDMI + Lineout");
            break;
        case 5:
            strcpy(sZDevName, "HDMI");
            break;
        default:
            strcpy(sZDevName, "default");
            break;
    }

    u32ChnCnt = pstAoDevInfo->stDevAttr.u32ChnCnt;
    for (u32ChnIdx = 0; u32ChnIdx < u32ChnCnt; u32ChnIdx++)
    {
        pstChanInfo       = &pstAoDevInfo->astChanInfo[u32ChnIdx];
        pstAoUsrQueueInfo = &pstChanInfo->stUsrQueueInfo;
        bMuteEnable       = pstChanInfo->bMuteEnable;

        CamOsGetMonotonicTime(&stAoHwCurrentTime);
        u64RunTime = stAoHwCurrentTime.nSec - pstAoDevInfo->u64StartTime;

        handle.OnPrintOut(handle, "-----Start AO CHN%d STATUS----------------------------------------------------------------------\n\n",
                          u32ChnIdx);
        handle.OnPrintOut(handle, "AoDev         AoChn  bMuteEnable  RunTime\n");
        handle.OnPrintOut(handle, "%-12s  %-5d  %-10d  %-16lld\n\n", sZDevName, u32ChnIdx, bMuteEnable, u64RunTime);

        handle.OnPrintOut(handle, "-----Start AO CHN%d Usr Queue STATUS------------------------------------------------------------\n\n",
                          u32ChnIdx);
        handle.OnPrintOut(handle, "AoDev         AoChn  MaxSize           RemainSize        TotalSize         RunTime\n");
        handle.OnPrintOut(handle, "%-12s  %-5d  %-16d  %-16d  %-16lld  %-16lld\n\n", sZDevName, u32ChnIdx, pstAoUsrQueueInfo->s32Max,
                          pstAoUsrQueueInfo->s32Size, pstAoUsrQueueInfo->u64GetTotalSize, pstAoUsrQueueInfo->u64RunTime);

        handle.OnPrintOut(handle, "-----End AO Chn%d STATUS------------------------------------------------------------------------\n\n",
                          u32ChnIdx);
        handle.OnPrintOut(handle, "\n\n");
    }

    DBG_INFO(702, "Dev%d exit %s.\n", u32DevId, __func__);

    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    DBG_INFO(709, "Dev%d enter %s.\n", u32DevId, __func__);
    DBG_INFO(710, "Dev%d exit %s.\n", u32DevId, __func__);
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_OnDumpOutputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    DBG_INFO(720, "Dev%d enter %s.\n", u32DevId, __func__);
    DBG_INFO(721, "Dev%d exit %s.\n", u32DevId, __func__);
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(731, "Dev%d enter %s.\n", u32DevId, __func__);
    MI_SYS_BUG_ON(732, handle.OnPrintOut == NULL);
    handle.OnPrintOut(handle, "set_ao_mute [ON/on/1, OFF/off/0];        Enable/Disable AO mute.\n");
    handle.OnPrintOut(handle, "set_ao_volume [ChnID] [-60 ~ 30dB];      Set AO volume.\n");
    handle.OnPrintOut(handle, "set_ao_src_volume [ChnID] [-60 ~ 30dB];  Set AO Src volume.\n");
    handle.OnPrintOut(handle, "dump [Path] [ON/on/1, OFF/off/0];                Dump pcm data\n");
    DBG_INFO(737, "Dev%d exit %s.\n", u32DevId, __func__);
    return s32Ret;
}

static MI_S32 _MI_AO_ProcSetAoMute(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32ChnIdx               = 0;
    _MI_AO_DevInfo_t *pstAoDevInfo = (_MI_AO_DevInfo_t *)pUsrData;

    DBG_INFO(750, "Dev%d enter %s.\n", u32DevId, __func__);

    MI_SYS_BUG_ON(752, handle.OnPrintOut == NULL);

    if (argc != 3)
    {
        goto DISPLAY_HELP;
    }

    if ((0 == strcmp(argv[1], "0")) || (0 == strcmp(argv[1], "1")))
    {
        u32ChnIdx = simple_strtol(argv[1], NULL, 10);
    }
    else
    {
        goto DISPLAY_HELP;
    }

    if ((0 == strcmp(argv[2], "ON")) || (0 == strcmp(argv[2], "on")) || (0 == strcmp(argv[2], "1")))
    {
        pstAoDevInfo->astChanInfo[u32ChnIdx].bMuteEnable = TRUE;
    }
    else if ((0 == strcmp(argv[2], "OFF")) || (0 == strcmp(argv[2], "off")) || (0 == strcmp(argv[2], "0")))
    {
        pstAoDevInfo->astChanInfo[u32ChnIdx].bMuteEnable = FALSE;
    }
    else
    {
        goto DISPLAY_HELP;
    }

    DBG_INFO(785, "Dev%d exit %s.\n", u32DevId, __func__);
    return MI_SUCCESS;

DISPLAY_HELP:
    handle.OnPrintOut(handle, "Illegal command format.\n");
    handle.OnPrintOut(handle, "set_ao_mute [Chn Index 0/1] [ON/on/1, OFF/off/0].\n");
    DBG_INFO(791, "Dev%d exit %s failed.\n", u32DevId, __func__);
    return MI_AO_ERR_NOT_SUPPORT;
}

static MI_S32 _MI_AO_ProcSetAoVolume(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret                  = MI_SUCCESS;
    _MI_AO_DevInfo_t *pstAoDevInfo = (_MI_AO_DevInfo_t *)pUsrData;
    MI_S32 s32VolumeDb;
    MI_U8 u8ChnIdx;

    DBG_INFO(807, "Dev%d enter %s.\n", u32DevId, __func__);

    MI_SYS_BUG_ON(809, handle.OnPrintOut == NULL);

    if (argc == 3)
    {
        u8ChnIdx    = CamOsStrtoul(argv[1], NULL, 10);
        s32VolumeDb = CamOsStrtol(argv[2], NULL, 10);

        if (u8ChnIdx >= MI_AO_MAX_CHN_NUM)
        {
            handle.OnPrintOut(handle, "Illegal Ao ChnID. Only support [0,1].\n");
            handle.OnPrintOut(handle, "set_ao_volume [ChnID] [-60 ~ +30dB].\n");
            return MI_AO_ERR_ILLEGAL_PARAM;
        }

        if ((s32VolumeDb < -60) || (s32VolumeDb > 30))
        {
            handle.OnPrintOut(handle, "Illegal ao volume. Only support [-60 ~ +30]dB.\n");
            handle.OnPrintOut(handle, "set_ao_volume [ChnID] [-60 ~ +30dB].\n");
            return MI_AO_ERR_ILLEGAL_PARAM;
        }

        s32Ret = MHAL_AUDIO_SetGainOut(pstAoDevInfo->AoDevId, s32VolumeDb, u8ChnIdx, 7);
        if (MI_SUCCESS != s32Ret)
        {
            handle.OnPrintOut(handle, "Dev%d Chn%d failed to MHAL_AUDIO_SetGainOut.\n", u32DevId, u8ChnIdx);
            return s32Ret;
        }
        pstAoDevInfo->s32VolumeDb[u8ChnIdx] = s32VolumeDb;
    }
    else
    {
        handle.OnPrintOut(handle, "Illegal command format.\n");
        handle.OnPrintOut(handle, "set_ao_volume [ChnID] [-60 ~ +30dB].\n");
        s32Ret = MI_AO_ERR_NOT_SUPPORT;
    }

    DBG_INFO(847, "Dev%d exit %s.\n", u32DevId, __func__);
    return s32Ret;
}

static MI_S32 _MI_AO_ProcSetAoSrcVolume(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret                  = MI_SUCCESS;
    _MI_AO_DevInfo_t *pstAoDevInfo = (_MI_AO_DevInfo_t *)pUsrData;
    MI_S32 s32VolumeDb;
    MI_U8 u8ChnIdx;

    DBG_INFO(863, "Dev%d enter %s.\n", u32DevId, __func__);

    MI_SYS_BUG_ON(865, handle.OnPrintOut == NULL);

    if (argc == 3)
    {
        u8ChnIdx    = CamOsStrtoul(argv[1], NULL, 10);
        s32VolumeDb = CamOsStrtol(argv[2], NULL, 10);

        if (u8ChnIdx >= MI_AO_MAX_CHN_NUM)
        {
            handle.OnPrintOut(handle, "Illegal Ao ChnID. Only support [0,1].\n");
            handle.OnPrintOut(handle, "set_ao_src_volume [ChnID] [-60 ~ +30dB].\n");
            return MI_AO_ERR_ILLEGAL_PARAM;
        }

        if ((s32VolumeDb < -60) || (s32VolumeDb > 30))
        {
            handle.OnPrintOut(handle, "Illegal ao volume. Only support [-60 ~ +30]dB.\n");
            handle.OnPrintOut(handle, "set_ao_src_volume [ChnID] [-60 ~ +30dB].\n");
            return MI_AO_ERR_ILLEGAL_PARAM;
        }

        s32Ret = MHAL_AUDIO_SetSrcGain(pstAoDevInfo->AoDevId, s32VolumeDb, u8ChnIdx);
        if (MI_SUCCESS != s32Ret)
        {
            handle.OnPrintOut(handle, "Dev%d Chn%d failed to MHAL_AUDIO_SetSrcGain.\n", pstAoDevInfo->AoDevId, u8ChnIdx);
            return s32Ret;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Illegal command format.\n");
        handle.OnPrintOut(handle, "set_ao_src_volume [ChnID] [-60 ~ +30dB].\n");
        s32Ret = MI_AO_ERR_NOT_SUPPORT;
    }

    DBG_INFO(900, "Dev%d exit %s.\n", u32DevId, __func__);
    return s32Ret;
}

static MI_S32 _MI_AO_WriteFilePcm(_MI_AO_DumpPcmInfo_t *pstDumpInfo, MI_S8 *ps8Buff, MI_U32 u32Len)
{
    mm_segment_t old_fs;
    struct file *pstWriteFile = pstDumpInfo->pstFile;

    MI_SYS_BUG_ON(923, NULL == pstWriteFile);

    old_fs = get_fs();
    set_fs(KERNEL_DS);
    vfs_write(pstWriteFile, ps8Buff, u32Len, &pstWriteFile->f_pos);
    set_fs(old_fs);
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_ProcDumpPcm(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret                  = MI_SUCCESS;
    _MI_AO_DevInfo_t *pstAoDevInfo = (_MI_AO_DevInfo_t *)pUsrData;
    MI_AUDIO_DEV AoDevId           = pstAoDevInfo->AoDevId;
    MI_U8 au8Path[256]             = {0};
    MI_U32 u32OutSampleRate        = pstAoDevInfo->stDevAttr.eSamplerate;
    MI_U8 au8SoundMode[15]         = "\0";

    DBG_INFO(950, "Dev%d enter %s.\n", u32DevId, __func__);

    MI_SYS_BUG_ON(952, handle.OnPrintOut == NULL);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        handle.OnPrintOut(handle, "MI_AO Dev%d is disable. \n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (E_MI_AUDIO_SOUND_MODE_MONO == pstAoDevInfo->stDevAttr.eSoundmode)
    {
        strcpy(au8SoundMode, "MONO");
    }
    else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAoDevInfo->stDevAttr.eSoundmode)
    {
        strcpy(au8SoundMode, "STEREO");
    }

    if (argc != 3)
    {
        handle.OnPrintOut(handle, "Illegal command format.\n");
        handle.OnPrintOut(handle, "dump [Path] [ON/on/1, OFF/off/0].\n");
        return MI_AO_ERR_NOT_SUPPORT;
    }

    if (argv[1][strlen(argv[1]) - 1] == '/')
    {
        sprintf(au8Path, "%sDev%d_%d_%s.pcm", argv[1], AoDevId, u32OutSampleRate, au8SoundMode);
    }
    else
    {
        sprintf(au8Path, "%s/Dev%d_%d_%s.pcm", argv[1], AoDevId, u32OutSampleRate, au8SoundMode);
    }

    if ((0 == strcmp(argv[2], "ON")) || (0 == strcmp(argv[2], "on")) || (0 == strcmp(argv[2], "1")))
    {
        if (TRUE == _gastAoDumpPcmInfo[AoDevId].bDumpEnable)
        {
            handle.OnPrintOut(handle, "MI_AO Dev%d is dumping. \n", AoDevId);
            return MI_SUCCESS;
        }

        handle.OnPrintOut(handle, "Dump start !!!\n");
        handle.OnPrintOut(handle, "Path:%s\n", au8Path);
        _gastAoDumpPcmInfo[AoDevId].pstFile = filp_open(au8Path, O_RDWR | O_CREAT | O_TRUNC, 0644);
        if (IS_ERR(_gastAoDumpPcmInfo[AoDevId].pstFile))
        {
            handle.OnPrintOut(handle, "Open Failed:%s\n", au8Path);
            return MI_AO_ERR_ILLEGAL_PARAM;
        }
        _gastAoDumpPcmInfo[AoDevId].bDumpEnable = TRUE;
    }
    else if ((0 == strcmp(argv[2], "OFF")) || (0 == strcmp(argv[2], "off")) || (0 == strcmp(argv[2], "0")))
    {
        if (FALSE == _gastAoDumpPcmInfo[AoDevId].bDumpEnable)
        {
            handle.OnPrintOut(handle, "MI_AO Dev%d is not dumping. \n", AoDevId);
            return MI_SUCCESS;
        }
        handle.OnPrintOut(handle, "Dump end !!!\n");
        filp_close(_gastAoDumpPcmInfo[AoDevId].pstFile, NULL);
        _gastAoDumpPcmInfo[AoDevId].bDumpEnable = FALSE;
    }
    else
    {
        handle.OnPrintOut(handle, "Illegal command format!\n");
        handle.OnPrintOut(handle, "dump [Path] [ON/on/1, OFF/off/0].\n");
        s32Ret = MI_AO_ERR_NOT_SUPPORT;
    }

    DBG_INFO(1026, "Dev%d exit %s.\n", u32DevId, __func__);

    return s32Ret;
}

static MI_S32 _MI_AO_CreateDevice(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    mi_sys_ModuleDevInfo_t stModInfo;
    MI_SYS_DRV_HANDLE hDevSysHandle = NULL;
    mi_sys_ModuleDevProcfsOps_t pstModuleProcfsOps;

    DBG_INFO(1047, "Dev%d enter %s.\n", AoDevId, __func__);

    MI_AO_CHECK_DEVID(1050, AoDevId);

    memset(&stModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    stModInfo.eModuleId          = E_MI_MODULE_ID_AO;
    stModInfo.u32DevId           = AoDevId;
    stModInfo.u32DevInputPortNum = 0;
    stModInfo.u32DevOutputPortNum = 0;
    stModInfo.u32DevChnNum       = 0;
    stModInfo.u32DevPassNum      = 1;

    memset(&pstModuleProcfsOps, 0, sizeof(mi_sys_ModuleDevProcfsOps_t));
    pstModuleProcfsOps.OnDumpDevAttr       = _MI_AO_IMPL_OnDumpDevAttr;
    pstModuleProcfsOps.OnDumpChannelAttr   = _MI_AO_IMPL_OnDumpChannelAttr;
    pstModuleProcfsOps.OnDumpInputPortAttr = _MI_AO_IMPL_OnDumpInputPortAttr;
    pstModuleProcfsOps.OnDumpOutPortAttr   = _MI_AO_IMPL_OnDumpOutputPortAttr;
    pstModuleProcfsOps.OnHelp              = _MI_AO_IMPL_OnHelp;

    hDevSysHandle = mi_sys_RegisterDev(&stModInfo, &_gastAoDevInfo[AoDevId], &pstModuleProcfsOps,
                                       MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (NULL == hDevSysHandle)
    {
        DBG_ERR(1088, "MI AO device %d fail to register dev.\n", AoDevId);
        return MI_AO_ERR_BUSY;
    }
    _gastAoDevInfo[AoDevId].hDevSysHandle = hDevSysHandle;

    mi_sys_RegistCommand("set_ao_mute", 2, _MI_AO_ProcSetAoMute, hDevSysHandle);
    mi_sys_RegistCommand("set_ao_volume", 2, _MI_AO_ProcSetAoVolume, hDevSysHandle);
    mi_sys_RegistCommand("set_ao_src_volume", 2, _MI_AO_ProcSetAoSrcVolume, hDevSysHandle);
    mi_sys_RegistCommand("dump", 2, _MI_AO_ProcDumpPcm, hDevSysHandle);

    DBG_INFO(1103, "Dev%d exit %s.\n", AoDevId, __func__);

    return s32Ret;
}

static MI_S32 _MI_AO_DestroyDevice(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(1117, "Dev%d enter %s.\n", AoDevId, __func__);

    MI_AO_CHECK_DEVID(1120, AoDevId);
    s32Ret = mi_sys_UnRegisterDev(_gastAoDevInfo[AoDevId].hDevSysHandle);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1125, "MI AO device %d fail to unregister dev.\n", AoDevId);
    }

    DBG_INFO(1128, "Dev%d exit %s.\n", AoDevId, __func__);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_UpdateQueueStatus(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, _MI_AO_IMPL_QueueInfo_t *pstQueueInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    DBG_INFO(1136, "Dev%d Chn%d enter %s.\n", AoDevId, AoChn, __func__);

    MI_AO_CHECK_DEVID(1138, AoDevId);
    MI_AO_CHECK_CHNID(1139, AoChn);
    MI_AO_CHECK_POINTER(1140, pstQueueInfo);

    memcpy(&_gastAoDevInfo[AoDevId].astChanInfo[AoChn].stUsrQueueInfo, pstQueueInfo, sizeof(_MI_AO_IMPL_QueueInfo_t));

    DBG_INFO(1146, "Dev%d Chn%d exit %s.\n", AoDevId, AoChn, __func__);
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_InitData(_MI_AO_DevInfo_t *pstData, MI_AUDIO_DEV AoDevId)
{
    DBG_INFO(1152, "Dev%d enter %s.\n", AoDevId, __func__);
    memset(pstData, 0, sizeof(*pstData));
    pstData->AoDevId = AoDevId;
    DBG_INFO(1155, "Dev%d exit %s.\n", AoDevId, __func__);
    return MI_SUCCESS;
}

MI_S32 _MI_AO_Init(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AUDIO_DEV AoDevId;
    MI_U8 u8ChnIdx;

    DBG_INFO(1166, "Enter %s.\n", __func__);

    if (CamOsAtomicRead(&stAoRefCount) != 0)
    {
        DBG_INFO(1171, "Ao module is already init.\n");
        CamOsAtomicIncReturn(&stAoRefCount);
        DBG_INFO(1173, "Exit %s.\n", __func__);
        return MI_SUCCESS;
    }

    for (AoDevId = 0; AoDevId < MI_AO_MAX_DEV_NUM; AoDevId++)
    {
        _MI_AO_IMPL_InitData(&_gastAoDevInfo[AoDevId], AoDevId);
        memset(_gastAoDumpPcmInfo, 0, sizeof(_gastAoDumpPcmInfo));
    }

    s32Ret = MHAL_AUDIO_Init(NULL);
    if (MI_SUCCESS == s32Ret)
    {
        DBG_INFO(1197, "MI_AO init success. \n");
    }
    else
    {
        DBG_INFO(1201, "MI_AO init fail. \n");
        DBG_INFO(1202, "Exit %s failed.\n", __func__);
        return s32Ret;
    }

    memset(_gastAoTimerInfo, 0, sizeof(_gastAoTimerInfo));
    memset(_gastAoDumpPcmInfo, 0, sizeof(_gastAoDumpPcmInfo));

    for (u8ChnIdx = 0; u8ChnIdx < MI_AO_MAX_CHN_NUM; u8ChnIdx++)
    {
        s32Ret = MHAL_AUDIO_SetGainOut(0, 0, u8ChnIdx, 7);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1216, "Dev%d Chn%d failed to MHAL_AUDIO_SetGainOut.\n", 0, u8ChnIdx);
            break;
        }
    }

    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1223, "Failed to init Ao Gain.\n");
        DBG_INFO(1224, "Exit %s failed.\n", __func__);
        return s32Ret;
    }
    else
    {
        DBG_INFO(1229, "Init Ao Gain.\n");
    }

    CamOsAtomicIncReturn(&stAoRefCount);
    DBG_INFO(1237, "Init Ao success.\n");
    DBG_INFO(1238, "Exit %s.\n", __func__);
    return s32Ret;
}

MI_S32 _MI_AO_DeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AUDIO_DEV AoDevId;
    MI_S32 s32ChanlIdx;

    DBG_INFO(1248, "Enter %s.\n", __func__);

    if (CamOsAtomicDecReturn(&stAoRefCount) == 0)
    {
        for (AoDevId = 0; AoDevId < MI_AO_MAX_DEV_NUM; AoDevId++)
        {
            if (0 != _gastAoDevInfo[AoDevId].u64DevMmaBufAddr)
            {
                mi_sys_MMA_Free(_gastAoDevInfo[AoDevId].u64DevMmaBufAddr);
                _gastAoDevInfo[AoDevId].u64DevMmaBufAddr = 0;
            }

            for (s32ChanlIdx = 0; s32ChanlIdx < MI_AO_MAX_CHN_NUM; s32ChanlIdx++)
            {
                if (TRUE == _gastAoDevInfo[AoDevId].astChanInfo[s32ChanlIdx].bChanEnable)
                {
                    s32Ret = MI_AO_IMPL_DisableChn(AoDevId, s32ChanlIdx);
                    if (MI_SUCCESS != s32Ret)
                    {
                        DBG_ERR(1271, "Dev%d Chn%d MI_AO_IMPL_DisableChn failed.\n", AoDevId, s32ChanlIdx);
                    }
                }
            }

            if (TRUE == _gastAoDevInfo[AoDevId].bDevEnable)
            {
                s32Ret = MI_AO_IMPL_Disable(AoDevId);
                if (MI_SUCCESS != s32Ret)
                {
                    DBG_WRN(1281, "Dev%d MI_AO_IMPL_Disable failed\n", AoDevId);
                }
            }
        }

        MHAL_AUDIO_DeInit();
        if (MI_SUCCESS == s32Ret)
        {
            DBG_INFO(1289, "MI_AO Deinit success. \n");
        }
        else
        {
            DBG_INFO(1293, "MI_AO Deinit fail. \n");
        }
        DBG_INFO(1295, "Deinit Ao success.\n");
    }

    DBG_INFO(1300, "Exit %s.\n", __func__);
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_InitMhal(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_AUDIO_PcmCfg_t stDmaConfig;
    MHAL_AUDIO_I2sCfg_t stI2sConfig;
    MHAL_AUDIO_DEV AoutDevId;
    MHAL_AUDIO_Rate_e eMhalSampleRate;
    MI_U32 u32ChnCnt = 0;

    DBG_INFO(1314, "Dev%d enter %s.\n", AoDevId, __func__);

    MI_AO_CHECK_BITWIDTH(1317, _gastAoDevInfo[AoDevId].stDevAttr.eBitwidth);

    AoutDevId = AoDevId;

    switch (_gastAoDevInfo[AoDevId].stDevAttr.eSamplerate)
    {
        case E_MI_AUDIO_SAMPLE_RATE_8000:
            eMhalSampleRate = E_MHAL_AUDIO_RATE_8K;
            break;
        case E_MI_AUDIO_SAMPLE_RATE_11025:
            eMhalSampleRate = E_MHAL_AUDIO_RATE_11K;
            break;
        case E_MI_AUDIO_SAMPLE_RATE_12000:
            eMhalSampleRate = E_MHAL_AUDIO_RATE_12K;
            break;
        case E_MI_AUDIO_SAMPLE_RATE_16000:
            eMhalSampleRate = E_MHAL_AUDIO_RATE_16K;
            break;
        case E_MI_AUDIO_SAMPLE_RATE_22050:
            eMhalSampleRate = E_MHAL_AUDIO_RATE_22K;
            break;
        case E_MI_AUDIO_SAMPLE_RATE_24000:
            eMhalSampleRate = E_MHAL_AUDIO_RATE_24K;
            break;
        case E_MI_AUDIO_SAMPLE_RATE_32000:
            eMhalSampleRate = E_MHAL_AUDIO_RATE_32K;
            break;
        case E_MI_AUDIO_SAMPLE_RATE_44100:
            eMhalSampleRate = E_MHAL_AUDIO_RATE_44K;
            break;
        case E_MI_AUDIO_SAMPLE_RATE_48000:
            eMhalSampleRate = E_MHAL_AUDIO_RATE_48K;
            break;
        default:
            DBG_ERR(1379, "This chip does not support this sample rate[%d]!!!\n", _gastAoDevInfo[AoDevId].stDevAttr.eSamplerate);
            return MI_AO_ERR_ILLEGAL_PARAM;
    }

    if (E_MI_AUDIO_SOUND_MODE_MONO == _gastAoDevInfo[AoDevId].stDevAttr.eSoundmode)
    {
        u32ChnCnt = _gastAoDevInfo[AoDevId].stDevAttr.u32ChnCnt;
    }
    else if (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAoDevInfo[AoDevId].stDevAttr.eSoundmode)
    {
        u32ChnCnt = _gastAoDevInfo[AoDevId].stDevAttr.u32ChnCnt * 2;
    }

    _gastAoDevInfo[AoDevId].bInterleaved = TRUE;
    memset(&stDmaConfig, 0, sizeof(stDmaConfig));
    stDmaConfig.eWidth       = (MHAL_AUDIO_BitWidth_e)_gastAoDevInfo[AoDevId].stDevAttr.eBitwidth;
    stDmaConfig.eRate        = eMhalSampleRate;
    stDmaConfig.u16Channels  = u32ChnCnt;
    stDmaConfig.bInterleaved = _gastAoDevInfo[AoDevId].bInterleaved;
    stDmaConfig.u32PeriodSize  = _gastAoDevInfo[AoDevId].stDevAttr.u32PtNumPerFrm * stDmaConfig.u16Channels * 2;
    stDmaConfig.phyDmaAddr     = _gastAoDevInfo[AoDevId].u64DMAPhyBufAddr;
    stDmaConfig.u32BufferSize  = _gastAoDevInfo[AoDevId].u32DmaBufferSize;
    stDmaConfig.u32StartThres  = _gastAoDevInfo[AoDevId].stDevAttr.u32PtNumPerFrm * u32ChnCnt * 2;
    stDmaConfig.pu8DmaArea     = _gastAoDevInfo[AoDevId].pVirDMABufAddr;

    s32Ret = MHAL_AUDIO_ConfigPcmOut(AoutDevId, &stDmaConfig);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1410, "Dev%d fail to call MHAL_AUDIO_ConfigPcmOut.\n", AoDevId);
        return s32Ret;
    }
    else
    {
        DBG_INFO(1415, "Dev%d MHAL_AUDIO_ConfigPcmIn success!!!\n", AoDevId);
    }

    if (1 == AoDevId)
    {
        memset(&stI2sConfig, 0, sizeof(stI2sConfig));
        stI2sConfig.eMode  = (MHAL_AUDIO_I2sMode_e)_gastAoDevInfo[AoDevId].stDevAttr.eWorkmode;
        stI2sConfig.eWidth = (MHAL_AUDIO_BitWidth_e)_gastAoDevInfo[AoDevId].stDevAttr.eBitwidth;
        stI2sConfig.eFmt   = (MHAL_AUDIO_I2sFmt_e)_gastAoDevInfo[AoDevId].stDevAttr.WorkModeSetting.stI2sConfig.eFmt;
        stI2sConfig.eMck   = (MHAL_AUDIO_I2sMck_e)_gastAoDevInfo[AoDevId].stDevAttr.WorkModeSetting.stI2sConfig.eMclk;
        stI2sConfig.eRate  = eMhalSampleRate;

        if (TRUE == _gastAoDevInfo[AoDevId].stDevAttr.WorkModeSetting.stI2sConfig.bSyncClock)
        {
            stI2sConfig.e4WireMode = E_MHAL_AUDIO_4WIRE_ON;
        }

        stI2sConfig.u16Channels = u32ChnCnt;
        if (u32ChnCnt < 2)
        {
            stI2sConfig.u16Channels = 2;
        }

        if ((E_MI_AUDIO_MODE_TDM_MASTER == _gastAoDevInfo[AoDevId].stDevAttr.eWorkmode)
            || (E_MI_AUDIO_MODE_TDM_SLAVE == _gastAoDevInfo[AoDevId].stDevAttr.eWorkmode))
        {
            stI2sConfig.u16Channels = _gastAoDevInfo[AoDevId].stDevAttr.WorkModeSetting.stI2sConfig.u32TdmSlots;
        }

        switch (_gastAoDevInfo[AoDevId].stDevAttr.WorkModeSetting.stI2sConfig.eI2sBitWidth)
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

        s32Ret = MHAL_AUDIO_ConfigI2sOut(AoutDevId, &stI2sConfig);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1485, "Dev%d fail to call MHAL_AUDIO_ConfigI2sIn.\n", AoDevId);
            return s32Ret;
        }
        else
        {
            DBG_INFO(1490, "Dev%d MHAL_AUDIO_ConfigI2sIn success!!!\n", AoDevId);
        }
    }

    s32Ret = MHAL_AUDIO_OpenPcmOut(AoutDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1497, "Dev%d fail to call MHAL_AUDIO_OpenPcmIn.\n", AoDevId);
        return s32Ret;
    }
    else
    {
        DBG_INFO(1502, "Dev%d MHAL_AUDIO_OpenPcmIn success!!!\n", AoDevId);
    }

    DBG_INFO(1505, "Dev%d exit %s.\n", AoDevId, __func__);
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_DeinitMhal(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_AUDIO_DEV AoutDevId;

    DBG_INFO(1514, "Dev%d enter %s.\n", AoDevId, __func__);

    AoutDevId = AoDevId;

    s32Ret = MHAL_AUDIO_StopPcmOut(AoutDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1522, "Dev%d fail to call MHAL_AUDIO_StopPcmOut.\n", AoDevId);
        goto UNLOCK_AND_RETURN;
    }
    else
    {
        DBG_INFO(1527, "Dev%d MHAL_AUDIO_StopPcmOut success.\n", AoDevId);
    }

    s32Ret = MHAL_AUDIO_ClosePcmOut(AoutDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1533, "Dev%d fail to call MHAL_AUDIO_ClosePcmOut.\n", AoDevId);
        goto UNLOCK_AND_RETURN;
    }
    else
    {
        DBG_INFO(1538, "Dev%d MHAL_AUDIO_ClosePcmOut success.\n", AoDevId);
    }

    DBG_INFO(1541, "Dev%d exit %s.\n", AoDevId, __func__);
    return s32Ret;

UNLOCK_AND_RETURN:
    DBG_INFO(1546, "Dev%d exit %s failed.\n", AoDevId, __func__);
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_AllocDmaBuffer(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32BitWidthByte;
    MI_U32 u32BlkSize;
    MI_U8 u8PrivatePoolName[64];
    const MI_SYSCFG_MmapInfo_t *pstMmapInfo = NULL;

    DBG_INFO(1558, "Dev%d enter %s.\n", AoDevId, __func__);

    MI_AO_TRANS_BITWIDTH_TO_BYTE(1562, _gastAoDevInfo[AoDevId].stDevAttr.eBitwidth, u32BitWidthByte);

    if ((0 != DmaBufferSize) && (0 == DmaBufferSize % 2048))
    {
        DBG_INFO(1566, "Dev%d use dma buffer size from customer!!!\n", AoDevId);
        DBG_INFO(1567, "Dev%d dma Buffer Size:%u\n", AoDevId, DmaBufferSize);
        u32BlkSize = DmaBufferSize;
    }
    else
    {
        DBG_INFO(1572, "Dev%d use dma buffer size from SDK setting!!!\n", AoDevId);
        u32BlkSize = _gastAoDevInfo[AoDevId].stDevAttr.eSamplerate * u32BitWidthByte / 2;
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

    _gastAoDevInfo[AoDevId].u32DmaBufferSize = u32BlkSize;
    MI_SYSCFG_GetMmapInfo("E_MMAP_ID_AO", &pstMmapInfo);
    if ((NULL != pstMmapInfo) && (_gastAoDevInfo[AoDevId].u32DmaBufferSize <= pstMmapInfo->u32Size))
    {
        DBG_INFO(1595, "Dev%d AO Addr =  0x%x \n", AoDevId, pstMmapInfo->u32Addr);
        DBG_INFO(1596, "Dev%d AO size =  0x%x \n", AoDevId, pstMmapInfo->u32Size);
        _gastAoDevInfo[AoDevId].u64DMAPhyBufAddr = pstMmapInfo->u32Addr;
    }
    else
    {
        memset(u8PrivatePoolName, 0, sizeof(u8PrivatePoolName));
        snprintf(u8PrivatePoolName, sizeof(u8PrivatePoolName) - 1, "ao-Dev%d-dma", AoDevId);

        s32Ret = mi_sys_PrivateDevChnHeapAlloc(_gastAoDevInfo[AoDevId].hDevSysHandle, 0, NULL, u8PrivatePoolName, u32BlkSize,
                                               &_gastAoDevInfo[AoDevId].u64DMAPhyBufAddr, FALSE);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1614, "Dev%d fail to alloc sys private device channel heap!!!\n", AoDevId);
            goto ERROR_RETURN;
        }
        DBG_INFO(1618, "Dev%d alloc dma buffer by mi_sys_PrivateDevChnHeapAlloc, phy addr[%lld] len[%d].\n", AoDevId,
                 _gastAoDevInfo[AoDevId].u64DMAPhyBufAddr, u32BlkSize);
    }

    _gastAoDevInfo[AoDevId].pVirDMABufAddr = mi_sys_Vmap(_gastAoDevInfo[AoDevId].u64DMAPhyBufAddr, u32BlkSize, FALSE);
    if (NULL == _gastAoDevInfo[AoDevId].pVirDMABufAddr)
    {
        DBG_ERR(1625, "Dev%d fail to vmap alloc buffer!!!\n", AoDevId);
        goto FREE_MMA_BUF;
    }
    DBG_INFO(1629, "Dev %d ao mma buffer addr, phy addr[%llu] vir addr[%p], phy[%llu] vir[%d].\n", AoDevId,
             _gastAoDevInfo[AoDevId].u64DMAPhyBufAddr, _gastAoDevInfo[AoDevId].pVirDMABufAddr,
             _gastAoDevInfo[AoDevId].u64DMAPhyBufAddr % 8, ((MI_U32)_gastAoDevInfo[AoDevId].pVirDMABufAddr) % 8);

    memset(_gastAoDevInfo[AoDevId].pVirDMABufAddr, 0, u32BlkSize);

    DBG_INFO(1635, "Dev%d exit %s.\n", AoDevId, __func__);
    return s32Ret;

FREE_MMA_BUF:
    if ((NULL != pstMmapInfo) && (_gastAoDevInfo[AoDevId].u32DmaBufferSize <= pstMmapInfo->u32Size))
    {
        DBG_INFO(1641, "AO Free buffer =  0x%x \n", pstMmapInfo->u32Addr);
    }
    else
    {
        s32Ret = mi_sys_PrivateDevChnHeapFree(_gastAoDevInfo[AoDevId].hDevSysHandle, 0, _gastAoDevInfo[AoDevId].u64DMAPhyBufAddr);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1648, "Dev%d fail to free sys private device channel heap!!!", AoDevId);
        }
        else
        {
            s32Ret = MI_AO_ERR_BUSY;
        }
    }

ERROR_RETURN:
    DBG_INFO(1656, "Dev%d exit %s failed.\n", AoDevId, __func__);
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_FreeDmaBuffer(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret                           = MI_SUCCESS;
    const MI_SYSCFG_MmapInfo_t *pstMmapInfo = NULL;

    DBG_INFO(1665, "Dev%d enter %s.\n", AoDevId, __func__);

    MI_AO_CHECK_DEVID(1667, AoDevId);

    mi_sys_UnVmap(_gastAoDevInfo[AoDevId].pVirDMABufAddr);
    MI_SYSCFG_GetMmapInfo("E_MMAP_ID_AO", &pstMmapInfo);
    if ((NULL != pstMmapInfo) && (_gastAoDevInfo[AoDevId].u32DmaBufferSize <= pstMmapInfo->u32Size))
    {
        DBG_INFO(1673, "AO Free buffer =  0x%x \n", pstMmapInfo->u32Addr);
    }
    else
    {
        s32Ret = mi_sys_PrivateDevChnHeapFree(_gastAoDevInfo[AoDevId].hDevSysHandle, 0, _gastAoDevInfo[AoDevId].u64DMAPhyBufAddr);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1680, "Dev%d fail to free sys private device channel heap!!!", AoDevId);
        }
    }

    DBG_INFO(1684, "Dev%d exit %s.\n", AoDevId, __func__);
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_AllocTmpBuffer(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32BlkSize;
    MI_U32 u32BitWidthByte;
    MI_U8 u8PrivatePoolName[64];
    const MI_SYSCFG_MmapInfo_t *pstMmapInfo = NULL;

    DBG_INFO(1696, "Dev%d enter %s.\n", AoDevId, __func__);

    MI_AO_TRANS_BITWIDTH_TO_BYTE(1699, _gastAoDevInfo[AoDevId].stDevAttr.eBitwidth, u32BitWidthByte);

    if ((0 != DmaBufferSize) && (0 == DmaBufferSize % 2048))
    {
        DBG_INFO(1703, "Dev%d use dma buffer size from customer!!!\n", AoDevId);
        DBG_INFO(1704, "Dev%d dma Buffer Size:%u\n", AoDevId, DmaBufferSize);
        u32BlkSize = DmaBufferSize;
    }
    else
    {
        DBG_INFO(1709, "Dev%d use dma buffer size from SDK setting!!!\n", AoDevId);
        u32BlkSize = _gastAoDevInfo[AoDevId].stDevAttr.eSamplerate * u32BitWidthByte / 2;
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

    _gastAoDevInfo[AoDevId].u32TmpBufferSize = u32BlkSize;
    MI_SYSCFG_GetMmapInfo("E_MMAP_ID_AO_TMP", &pstMmapInfo);
    if ((NULL != pstMmapInfo) && (_gastAoDevInfo[AoDevId].u32TmpBufferSize <= pstMmapInfo->u32Size))
    {
        DBG_INFO(1731, "Dev%d AO Addr =  0x%x \n", AoDevId, pstMmapInfo->u32Addr);
        DBG_INFO(1732, "Dev%d AO size =  0x%x \n", AoDevId, pstMmapInfo->u32Size);
        _gastAoDevInfo[AoDevId].u64TmpPhyBufAddr = pstMmapInfo->u32Addr;
    }
    else
    {
        memset(u8PrivatePoolName, 0, sizeof(u8PrivatePoolName));
        snprintf(u8PrivatePoolName, sizeof(u8PrivatePoolName) - 1, "ao-Dev%d-tmp", AoDevId);

        s32Ret = mi_sys_PrivateDevChnHeapAlloc(_gastAoDevInfo[AoDevId].hDevSysHandle, 0, NULL, u8PrivatePoolName, u32BlkSize,
                                               &_gastAoDevInfo[AoDevId].u64TmpPhyBufAddr, FALSE);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1750, "Dev%d fail to alloc sys private device channel heap!!!\n", AoDevId);
            goto ERROR_RETURN;
        }
        DBG_INFO(1754, "Dev%d alloc dma buffer by mi_sys_PrivateDevChnHeapAlloc, phy addr[%lld] len[%d].\n", AoDevId,
                 _gastAoDevInfo[AoDevId].u64TmpPhyBufAddr, u32BlkSize);
    }

    _gastAoDevInfo[AoDevId].pVirTmpBufAddr = mi_sys_Vmap(_gastAoDevInfo[AoDevId].u64TmpPhyBufAddr, u32BlkSize, FALSE);
    if (NULL == _gastAoDevInfo[AoDevId].pVirTmpBufAddr)
    {
        DBG_ERR(1761, "Dev%d fail to vmap alloc buffer!!!\n", AoDevId);
        goto FREE_MMA_BUF;
    }
    DBG_INFO(1765, "Dev %d ao mma buffer addr, phy addr[%llu] vir addr[%p], phy[%llu] vir[%d].\n", AoDevId,
             _gastAoDevInfo[AoDevId].u64TmpPhyBufAddr, _gastAoDevInfo[AoDevId].pVirTmpBufAddr,
             _gastAoDevInfo[AoDevId].u64TmpPhyBufAddr % 8, ((MI_U32)_gastAoDevInfo[AoDevId].pVirTmpBufAddr) % 8);

    memset(_gastAoDevInfo[AoDevId].pVirTmpBufAddr, 0, u32BlkSize);

    DBG_INFO(1770, "Dev%d exit %s.\n", AoDevId, __func__);
    return s32Ret;

FREE_MMA_BUF:
    if ((NULL != pstMmapInfo) && (_gastAoDevInfo[AoDevId].u32TmpBufferSize <= pstMmapInfo->u32Size))
    {
        DBG_INFO(1775, "AO Free tmp buffer =  0x%x \n", pstMmapInfo->u32Addr);
    }
    else
    {
        s32Ret = mi_sys_PrivateDevChnHeapFree(_gastAoDevInfo[AoDevId].hDevSysHandle, 0, _gastAoDevInfo[AoDevId].u64TmpPhyBufAddr);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1782, "Dev%d fail to free sys private device channel heap!!!", AoDevId);
        }
        else
        {
            s32Ret = MI_AO_ERR_BUSY;
        }
    }

ERROR_RETURN:
    DBG_INFO(1790, "Dev%d exit %s failed.\n", AoDevId, __func__);
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_FreeTmpBuffer(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret                           = MI_SUCCESS;
    const MI_SYSCFG_MmapInfo_t *pstMmapInfo = NULL;

    DBG_INFO(1799, "Dev%d enter %s.\n", AoDevId, __func__);

    MI_AO_CHECK_DEVID(1801, AoDevId);

    mi_sys_UnVmap(_gastAoDevInfo[AoDevId].pVirTmpBufAddr);
    MI_SYSCFG_GetMmapInfo("E_MMAP_ID_AO_TMP", &pstMmapInfo);
    if ((NULL != pstMmapInfo) && (_gastAoDevInfo[AoDevId].u32TmpBufferSize <= pstMmapInfo->u32Size))
    {
        DBG_INFO(1807, "AO Free tmp buffer =  0x%x \n", pstMmapInfo->u32Addr);
    }
    else
    {
        s32Ret = mi_sys_PrivateDevChnHeapFree(_gastAoDevInfo[AoDevId].hDevSysHandle, 0, _gastAoDevInfo[AoDevId].u64TmpPhyBufAddr);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1814, "Dev%d fail to free sys private device channel heap!!!", AoDevId);
        }
    }

    DBG_INFO(1818, "Dev%d exit %s.\n", AoDevId, __func__);
    return s32Ret;
}

MI_BOOL _MI_AO_CheckChannelCount(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_BOOL bFound    = FALSE;
    MI_U8 *u8pChnCnt  = NULL;
    MI_U8 u8ArraySize = 0;
    MI_U8 i           = 0;

    MI_U8 u8LineOutSupportChnCntMono[] = {1, 2};
    MI_U8 u8LineOutSupportChnCntStereo[] = {1};
    MI_U8 u8NormalI2sTxSupportChnCntMono[] = {1, 2};
    MI_U8 u8NormalI2sTxSupportChnCntStereo[] = {1};
    MI_U8 u8TdmI2sTxSupportChnCntMono[] = {1, 2};
    MI_U8 u8TdmI2sTxSupportChnCntStereo[] = {1};
    MI_U8 u8SingleDacSupportChnCntMono[] = {1};
    MI_U8 u8HdmiAndLineOutSupportChnCntMono[] = {1, 2};
    MI_U8 u8HdmiAndLineOutSupportChnCntStereo[] = {1};
    MI_U8 u8HdmiSupportChnCntMono[] = {1, 2};
    MI_U8 u8HdmiSupportChnCntStereo[] = {1};

    DBG_INFO(1885, "Dev%d enter %s.\n", AoDevId, __func__);
    DBG_INFO(1886, "Dev%d sound mode[%d] u32Chncnt[%d].\n", AoDevId, pstAttr->eSoundmode, pstAttr->u32ChnCnt);

    if (0 == pstAttr->u32ChnCnt)
    {
        return FALSE;
    }

    if (E_MI_AUDIO_SOUND_MODE_QUEUE == pstAttr->eSoundmode)
    {
        DBG_ERR(1895, "MI_AO does not support queue mode.\n");
        return FALSE;
    }

    if (E_MI_AUDIO_SOUND_MODE_MONO == pstAttr->eSoundmode)
    {
        if (0 == AoDevId)
        {
            u8pChnCnt   = u8LineOutSupportChnCntMono;
            u8ArraySize = sizeof(u8LineOutSupportChnCntMono) / sizeof(u8LineOutSupportChnCntMono[0]);
        }
        else if (1 == AoDevId)
        {
            if ((E_MI_AUDIO_MODE_I2S_MASTER == pstAttr->eWorkmode) || (E_MI_AUDIO_MODE_I2S_SLAVE == pstAttr->eWorkmode))
            {
                u8pChnCnt   = u8NormalI2sTxSupportChnCntMono;
                u8ArraySize = sizeof(u8NormalI2sTxSupportChnCntMono) / sizeof(u8NormalI2sTxSupportChnCntMono[0]);
            }
            else if ((E_MI_AUDIO_MODE_TDM_MASTER == pstAttr->eWorkmode) || (E_MI_AUDIO_MODE_TDM_SLAVE == pstAttr->eWorkmode))
            {
                u8pChnCnt   = u8TdmI2sTxSupportChnCntMono;
                u8ArraySize = sizeof(u8TdmI2sTxSupportChnCntMono) / sizeof(u8TdmI2sTxSupportChnCntMono[0]);
            }
        }
        else if ((2 == AoDevId) || (3 == AoDevId))
        {
            u8pChnCnt   = u8SingleDacSupportChnCntMono;
            u8ArraySize = sizeof(u8SingleDacSupportChnCntMono) / sizeof(u8SingleDacSupportChnCntMono[0]);
        }
        else if (4 == AoDevId)
        {
            u8pChnCnt   = u8HdmiAndLineOutSupportChnCntMono;
            u8ArraySize = sizeof(u8HdmiAndLineOutSupportChnCntMono) / sizeof(u8HdmiAndLineOutSupportChnCntMono[0]);
        }
        else if (5 == AoDevId)
        {
            u8pChnCnt   = u8HdmiSupportChnCntMono;
            u8ArraySize = sizeof(u8HdmiSupportChnCntMono) / sizeof(u8HdmiSupportChnCntMono[0]);
        }
    }
    else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAttr->eSoundmode)
    {
        if (0 == AoDevId)
        {
            u8pChnCnt   = u8LineOutSupportChnCntStereo;
            u8ArraySize = sizeof(u8LineOutSupportChnCntStereo) / sizeof(u8LineOutSupportChnCntStereo[0]);
        }
        else if (1 == AoDevId)
        {
            if ((E_MI_AUDIO_MODE_I2S_MASTER == pstAttr->eWorkmode) || (E_MI_AUDIO_MODE_I2S_SLAVE == pstAttr->eWorkmode))
            {
                u8pChnCnt   = u8NormalI2sTxSupportChnCntStereo;
                u8ArraySize = sizeof(u8NormalI2sTxSupportChnCntStereo) / sizeof(u8NormalI2sTxSupportChnCntStereo[0]);
            }
            else if ((E_MI_AUDIO_MODE_TDM_MASTER == pstAttr->eWorkmode) || (E_MI_AUDIO_MODE_TDM_SLAVE == pstAttr->eWorkmode))
            {
                u8pChnCnt   = u8TdmI2sTxSupportChnCntStereo;
                u8ArraySize = sizeof(u8TdmI2sTxSupportChnCntStereo) / sizeof(u8TdmI2sTxSupportChnCntStereo[0]);
            }
        }
        else if (4 == AoDevId)
        {
            u8pChnCnt   = u8HdmiAndLineOutSupportChnCntStereo;
            u8ArraySize = sizeof(u8HdmiAndLineOutSupportChnCntStereo) / sizeof(u8HdmiAndLineOutSupportChnCntStereo[0]);
        }
        else if (5 == AoDevId)
        {
            u8pChnCnt   = u8HdmiSupportChnCntStereo;
            u8ArraySize = sizeof(u8HdmiSupportChnCntStereo) / sizeof(u8HdmiSupportChnCntStereo[0]);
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

    DBG_INFO(2228, "Dev%d exit %s.\n", AoDevId, __func__);
    return bFound;
}

MI_BOOL _MI_AO_HdmiAttrCheck(MI_AUDIO_Attr_t *pstAttr)
{
    MI_BOOL ret = TRUE;
    DBG_INFO(2235, "Hdmi Enter %s.\n", __func__);
    DBG_INFO(2236, "Hdmi sample rate[%d].\n", pstAttr->eSamplerate);

    if ((E_MI_AUDIO_SAMPLE_RATE_32000 != pstAttr->eSamplerate) && (E_MI_AUDIO_SAMPLE_RATE_48000 != pstAttr->eSamplerate))
    {
        DBG_ERR(2241, "HDMI only supports 32/48KHz!!!\n");
        ret = FALSE;
    }
    DBG_INFO(2244, "Hdmi Exit %s.\n", __func__);
    return ret;
}

MI_BOOL _MI_AO_I2sTxAttrCheck(MI_AUDIO_Attr_t *pstAttr)
{
    DBG_INFO(2250, "I2s Tx enter %s.\n", __func__);
    DBG_INFO(2251, "I2s Tx mode[%d] sample rate[%d].\n", pstAttr->eWorkmode, pstAttr->eSamplerate);

    if ((E_MI_AUDIO_MODE_I2S_MASTER != pstAttr->eWorkmode) && (E_MI_AUDIO_MODE_I2S_SLAVE != pstAttr->eWorkmode)
        && (E_MI_AUDIO_MODE_TDM_MASTER != pstAttr->eWorkmode) && (E_MI_AUDIO_MODE_TDM_SLAVE != pstAttr->eWorkmode))
    {
        DBG_ERR(2257, "Invalid I2S mode[%d]!!!\n", pstAttr->eWorkmode);
        return FALSE;
    }

    if ((E_MI_AUDIO_SAMPLE_RATE_8000 != pstAttr->eSamplerate) && (E_MI_AUDIO_SAMPLE_RATE_16000 != pstAttr->eSamplerate)
        && (E_MI_AUDIO_SAMPLE_RATE_32000 != pstAttr->eSamplerate) && (E_MI_AUDIO_SAMPLE_RATE_48000 != pstAttr->eSamplerate))
    {
        DBG_ERR(2266, "Invalid I2S sample rate[%d]!!!\n", pstAttr->eSamplerate);
        return FALSE;
    }

    if (((E_MI_AUDIO_MODE_TDM_MASTER == pstAttr->eWorkmode) || (E_MI_AUDIO_MODE_TDM_SLAVE == pstAttr->eWorkmode))
        && ((4 != pstAttr->WorkModeSetting.stI2sConfig.u32TdmSlots) && (8 != pstAttr->WorkModeSetting.stI2sConfig.u32TdmSlots)))
    {
        DBG_ERR(2288, "This chip only supports 4/8 Tdm slots.\n");
        return FALSE;
    }

    if ((E_MI_AUDIO_BIT_WIDTH_16 != pstAttr->WorkModeSetting.stI2sConfig.eI2sBitWidth)
        && (E_MI_AUDIO_BIT_WIDTH_32 != pstAttr->WorkModeSetting.stI2sConfig.eI2sBitWidth))
    {
        DBG_ERR(2296, "This chip only supports 16/32 I2s bit width.\n");
        return FALSE;
    }

    DBG_INFO(2301, "I2s Tx exit %s.\n", __func__);
    return TRUE;
}

MI_S32 MI_AO_IMPL_SetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(2327, "Dev%d enter %s\n", AoDevId, __func__);

    MI_AO_CHECK_DEVID(2330, AoDevId);
    MI_AO_CHECK_POINTER(2331, pstAttr);

    DBG_INFO(2333,
             "Dev%d bitWidth enum[%d] sample rate[%d] sound mode[%d] I2s work mode[%d]\n        channel count[%d] ptNumPerFrm[%d] I2s "
             "bSyncClock[%d] I2s format enum[%d] Mclk enum[%d]\n        I2s Tdm slots[%d] I2s bitwidth enum[%d].\n",
             AoDevId, pstAttr->eBitwidth, pstAttr->eSamplerate, pstAttr->eSoundmode, pstAttr->eWorkmode, pstAttr->u32ChnCnt,
             pstAttr->u32PtNumPerFrm, pstAttr->WorkModeSetting.stI2sConfig.bSyncClock, pstAttr->WorkModeSetting.stI2sConfig.eFmt,
             pstAttr->WorkModeSetting.stI2sConfig.eMclk, pstAttr->WorkModeSetting.stI2sConfig.u32TdmSlots,
             pstAttr->WorkModeSetting.stI2sConfig.eI2sBitWidth);

    if (TRUE == _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(2348, "Dev%d has been already enbale device!!!\n", AoDevId);
        return MI_AO_ERR_NOT_PERM;
    }

    if ((0 == pstAttr->u32PtNumPerFrm) || (pstAttr->u32PtNumPerFrm > pstAttr->eSamplerate))
    {
        DBG_ERR(2355, "Dev%d invalid PtNum[%d]!!!\n", AoDevId, pstAttr->u32PtNumPerFrm);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }

    MI_AO_CHECK_BITWIDTH(2359, pstAttr->eBitwidth);
    MI_AO_CHECK_SAMPLERATE(2361, pstAttr->eSamplerate);

    if ((4 == AoDevId) || (5 == AoDevId))
    {
        if (FALSE == _MI_AO_HdmiAttrCheck(pstAttr))
        {
            return MI_AO_ERR_ILLEGAL_PARAM;
        }
    }

    if (1 == AoDevId)
    {
        if (FALSE == _MI_AO_I2sTxAttrCheck(pstAttr))
        {
            return MI_AO_ERR_ILLEGAL_PARAM;
        }
    }

    if (((2 == AoDevId) || (3 == AoDevId)) && (E_MI_AUDIO_SOUND_MODE_MONO != pstAttr->eSoundmode))
    {
        DBG_ERR(2400, "DAC0/DAC1 only support Mono mode.\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }

    if (FALSE == _MI_AO_CheckChannelCount(AoDevId, pstAttr))
    {
        DBG_ERR(2409, "Dev%d Invalid channel count!!!\n", AoDevId);
        if (0 == AoDevId)
        {
            if (E_MI_AUDIO_SOUND_MODE_MONO == pstAttr->eSoundmode)
            {
                DBG_ERR(2530, "DAC0/1 Mono mode only supports 1 or 2 channel(s)!!!\n");
            }
            else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAttr->eSoundmode)
            {
                DBG_ERR(2534, "DAC0/1 Stereo mode only supports 1 channel!!!\n");
            }
        }
        else if (1 == AoDevId)
        {
            if (E_MI_AUDIO_SOUND_MODE_MONO == pstAttr->eSoundmode)
            {
                DBG_ERR(2541, "I2S Tx Mono mode only supports 1 or 2 channel(s)!!!\n");
            }
            else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAttr->eSoundmode)
            {
                DBG_ERR(2545, "I2S Tx Stereo mode only supports 1 channel!!!\n");
            }
        }
        else if ((2 == AoDevId) || (3 == AoDevId))
        {
            DBG_ERR(2550, "DAC0/DAC1 only supports 1 channel!!!\n");
        }
        else if ((4 == AoDevId) || (5 == AoDevId))
        {
            if (E_MI_AUDIO_SOUND_MODE_MONO == pstAttr->eSoundmode)
            {
                DBG_ERR(2556, "Hdmi and LineOut Mono mode only supports 1 or 2 channel(s)!!!\n");
            }
            else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAttr->eSoundmode)
            {
                DBG_ERR(2560, "Hdmi and LineOut Stereo mode only supports 1 channel!!!\n");
            }
        }
        return MI_AO_ERR_ILLEGAL_PARAM;
    }

    memcpy(&_gastAoDevInfo[AoDevId].stDevAttr, pstAttr, sizeof(MI_AUDIO_Attr_t));
    _gastAoDevInfo[AoDevId].AoDevId     = AoDevId;
    _gastAoDevInfo[AoDevId].bDevAttrSet = TRUE;

    DBG_INFO(2611, "Dev%d exit %s\n", AoDevId, __func__);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_GetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(2629, "Dev%d enter %s\n", AoDevId, __func__);

    MI_AO_CHECK_DEVID(2632, AoDevId);
    MI_AO_CHECK_POINTER(2633, pstAttr);

    memcpy(pstAttr, &_gastAoDevInfo[AoDevId].stDevAttr, sizeof(MI_AUDIO_Attr_t));

    DBG_INFO(2637, "Dev%d exit %s\n", AoDevId, __func__);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_Enable(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    CamOsTimespec_t stTime;

    DBG_INFO(2656, "Dev%d enter %s\n", AoDevId, __func__);

    MI_AO_CHECK_DEVID(2659, AoDevId);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevAttrSet)
    {
        DBG_ERR(2664, "Dev%d has not be set pub attribute.\n", AoDevId);
        return MI_AO_ERR_NOT_CONFIG;
    }

    if (TRUE == _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_INFO(2670, "Dev%d exit %s\n", AoDevId, __func__);
        return MI_SUCCESS;
    }

    s32Ret = _MI_AO_CreateDevice(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2678, "Dev%d create device error!!!\n", AoDevId);
        goto ERROR_RETURN;
    }
    else
    {
        DBG_INFO(2683, "Dev%d create device success.\n", AoDevId);
    }

    s32Ret = _MI_AO_IMPL_AllocTmpBuffer(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2689, "Dev%d alloc tmp buffer error!!!\n", AoDevId);
        goto DESTROY_DEVICE;
    }
    else
    {
        DBG_INFO(2694, "Dev%d alloc tmp buffer success.\n", AoDevId);
    }

    s32Ret = _MI_AO_IMPL_AllocDmaBuffer(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2700, "Dev%d alloc dma buffer error!!!\n", AoDevId);
        goto FREE_TMP_BUF;
    }
    else
    {
        DBG_INFO(2705, "Dev%d alloc dma buffer success.\n", AoDevId);
    }

    s32Ret = _MI_AO_IMPL_InitMhal(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2711, "Dev%d init mhal error!!!\n", AoDevId);
        goto FREE_DMA_BUF;
    }
    else
    {
        DBG_INFO(2716, "Dev%d init mhal success.\n", AoDevId);
    }

    CamOsGetMonotonicTime(&stTime);
    _gastAoDevInfo[AoDevId].u64StartTime    = stTime.nSec;
    _gastAoDevInfo[AoDevId].bDevEnable      = TRUE;
    _gastAoDumpPcmInfo[AoDevId].bDumpEnable = FALSE;
    DBG_INFO(2723, "MI_AO IMPL Enable success. \n");

    DBG_INFO(2725, "Dev%d exit %s.\n", AoDevId, __func__);
    return s32Ret;

FREE_DMA_BUF:
    s32Ret = _MI_AO_IMPL_FreeDmaBuffer(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2742, "Dev%d failed to free dma buffer!!!\n", AoDevId);
    }

FREE_TMP_BUF:
    s32Ret = _MI_AO_IMPL_FreeTmpBuffer(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2749, "Dev%d failed to free tmp buffer!!!\n", AoDevId);
    }

DESTROY_DEVICE:
    s32Ret = _MI_AO_DestroyDevice(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2756, "Dev%d failed to destroy device!!!\n", AoDevId);
    }
    else
    {
        s32Ret = MI_AO_ERR_BUSY;
    }

ERROR_RETURN:
    DBG_INFO(2765, "Dev%d exit %s failed.\n", AoDevId, __func__);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_Disable(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnIdx;

    DBG_INFO(2781, "Dev%d enter %s.\n", AoDevId, __func__);

    MI_AO_CHECK_DEVID(2783, AoDevId);

    if (FALSE == _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(2787, "Dev%d has been disabled.\n", AoDevId);
        return MI_SUCCESS;
    }

    for (u32ChnIdx = 0; u32ChnIdx < MI_AO_MAX_CHN_NUM; u32ChnIdx++)
    {
        if (TRUE == _gastAoDevInfo[AoDevId].astChanInfo[u32ChnIdx].bChanEnable)
        {
            DBG_ERR(2795, "Dev%d Chn%d is enable.\n", AoDevId, u32ChnIdx);
            return MI_AO_ERR_BUSY;
        }
    }

    s32Ret = _MI_AO_IMPL_DeinitMhal(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2803, "Dev%d deinit mhal error!!!\n", AoDevId);
    }
    else
    {
        DBG_INFO(2807, "Dev%d deinit mhal success.\n", AoDevId);
    }

    s32Ret = _MI_AO_IMPL_FreeDmaBuffer(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2814, "Dev%d free dma buffer error!!!\n", AoDevId);
    }
    else
    {
        DBG_INFO(2818, "Dev%d free dma buffer success.\n", AoDevId);
    }

    s32Ret = _MI_AO_IMPL_FreeTmpBuffer(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2825, "Dev%d free tmp buffer error!!!\n", AoDevId);
    }
    else
    {
        DBG_INFO(2829, "Dev%d free tmp buffer success.\n", AoDevId);
    }

    s32Ret = _MI_AO_DestroyDevice(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2845, "Dev%d destroy device error!!!\n", AoDevId);
    }
    else
    {
        DBG_INFO(2849, "Dev%d destroy device success!\n", AoDevId);
    }

    _gastAoDevInfo[AoDevId].u32StartWriteSize = 0;
    _gastAoDevInfo[AoDevId].u64GetTotalSize   = 0;
    _gastAoDevInfo[AoDevId].bStartPcmOut      = FALSE;
    _gastAoDevInfo[AoDevId].bDevEnable        = FALSE;
    DBG_INFO(2857, "MI_AO IMPL Disable success. \n");

    DBG_INFO(2859, "Dev%d exit %s.\n", AoDevId, __func__);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_EnableChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(2877, "Dev%d Chn%d enter %s.\n", AoDevId, AoChn, __func__);

    MI_AO_CHECK_DEVID(2880, AoDevId);
    MI_AO_CHECK_CHNID(2881, AoChn);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(2885, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE == _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_INFO(2892, "Dev%d Chn%d exit %s.\n", AoDevId, AoChn, __func__);
        return MI_SUCCESS;
    }

    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanEnable    = TRUE;
    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].s32ChnId       = AoChn;
    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bPortEnable    = TRUE;
    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].s32InputPortId = 0;
    DBG_INFO(2918, "MI_AO Enable Chn success. \n");
    DBG_INFO(2919, "Dev%d Chn%d exit %s.\n", AoDevId, AoChn, __func__);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_DisableChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(2935, "Dev%d Chn%d enter %s.\n", AoDevId, AoChn, __func__);

    MI_AO_CHECK_DEVID(2938, AoDevId);
    MI_AO_CHECK_CHNID(2939, AoChn);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(2943, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (FALSE == _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_INFO(2950, "Dev%d Chn%d exit %s.\n", AoDevId, AoChn, __func__);
        return MI_SUCCESS;
    }

    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanEnable    = FALSE;
    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].s32ChnId       = AoChn;
    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bPortEnable    = FALSE;
    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].s32InputPortId = 0;
    DBG_INFO(2964, "MI_AO Disbale Chn success. \n");
    DBG_INFO(2965, "Dev%d Chn%d exit %s.\n", AoDevId, AoChn, __func__);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_PauseDev(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_AUDIO_DEV AoutDevId = AoDevId;

    DBG_INFO(2981, "Dev%d enter %s.\n", AoDevId, __func__);

    MI_AO_CHECK_DEVID(2984, AoDevId);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(2988, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE == _gastAoDevInfo[AoDevId].bDevPause)
    {
        DBG_ERR(2994, "Dev%d has been paused.\n", AoDevId);
        return MI_AO_ERR_NOT_PERM;
    }

    s32Ret = MHAL_AUDIO_PausePcmOut(AoutDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3001, "Dev%d failed to call MHAL_AUDIO_PausePcmOut!!!, error number:%d.\n", AoDevId, s32Ret);
        return MI_AO_ERR_BUSY;
    }
    else
    {
        DBG_INFO(3007, "Dev%d MHAL_AUDIO_PausePcmOut success.\n", AoDevId);
    }

    _gastAoDevInfo[AoDevId].bDevPause = TRUE;
    DBG_INFO(3011, "Dev%d exit %s.\n", AoDevId, __func__);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_ResumeDev(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_AUDIO_DEV AoutDevId = AoDevId;

    DBG_INFO(3026, "Dev%d enter %s.\n", AoDevId, __func__);

    MI_AO_CHECK_DEVID(3029, AoDevId);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(3033, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (FALSE == _gastAoDevInfo[AoDevId].bDevPause)
    {
        DBG_ERR(3039, "Dev%d has been resumed.\n", AoDevId);
        return MI_AO_ERR_NOT_PERM;
    }

    s32Ret = MHAL_AUDIO_ResumePcmOut(AoutDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3047, "Dev%d failed to call MHAL_AUDIO_ResumePcmOut!!!, error number:%d.\n", AoDevId, s32Ret);
        return MI_AO_ERR_BUSY;
    }
    else
    {
        DBG_INFO(3053, "Dev%d MHAL_AUDIO_ResumePcmOut success.\n", AoDevId);
    }

    _gastAoDevInfo[AoDevId].bDevPause = FALSE;
    DBG_INFO(3058, "Dev%d exit %s.\n", AoDevId, __func__);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_ClearChnBuf(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(3074, "Dev%d Chn%d enter %s.\n", AoDevId, AoChn, __func__);

    MI_AO_CHECK_DEVID(3077, AoDevId);
    MI_AO_CHECK_CHNID(3078, AoChn);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(3082, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(3088, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_ENABLED;
    }

    s32Ret = MHAL_AUDIO_PrepareToRestartPcmOut(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3095, "Dev%d Chn%d failed to call MHAL_AUDIO_PrepareToRestartPcmOut!!!, error number:%d.\n", AoDevId, AoChn, s32Ret);
        return MI_AO_ERR_BUSY;
    }
    else
    {
        DBG_INFO(3101, "Dev%d Chn%d MHAL_AUDIO_PrepareToRestartPcmOut success.\n", AoDevId, AoChn);
    }

    _gastAoDevInfo[AoDevId].u32StartWriteSize = 0;
    _gastAoDevInfo[AoDevId].bStartPcmOut      = FALSE;
    DBG_INFO(3106, "Dev%d Chn%d exit %s.\n", AoDevId, AoChn, __func__);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_QueryChnStat(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnState_t *pstStatus)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(3122, "Dev%d Chn%d enter %s.\n", AoDevId, AoChn, __func__);

    MI_AO_CHECK_DEVID(3125, AoDevId);
    MI_AO_CHECK_CHNID(3126, AoChn);
    MI_AO_CHECK_POINTER(3127, pstStatus);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(3131, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(3137, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_ENABLED;
    }

    memset(pstStatus, 0, sizeof(MI_AO_ChnState_t));
    s32Ret = MHAL_AUDIO_GetPcmOutCurrDataLen(AoDevId, &pstStatus->u32ChnBusyNum);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3145, "Dev%d Chn%d failed to call MHAL_AUDIO_GetPcmOutCurrDataLen!!!, error number:%d.\n", AoDevId, AoChn, s32Ret);
        return MI_AO_ERR_BUSY;
    }
    else
    {
        DBG_INFO(3151, "Dev%d Chn%d MHAL_AUDIO_GetPcmOutCurrDataLen success.\n", AoDevId, AoChn);
    }

    pstStatus->u32ChnTotalNum = _gastAoDevInfo[AoDevId].u32DmaBufferSize;
    pstStatus->u32ChnFreeNum  = pstStatus->u32ChnTotalNum - pstStatus->u32ChnBusyNum;

    DBG_INFO(3157, "Dev%d Chn%d exit %s.\n", AoDevId, AoChn, __func__);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_SetVolume(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_S32 s32VolumeDb, MI_AO_GainFading_e eFading)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_AUDIO_DEV AoutDevId = AoDevId;
    MS_S16 s16Gain           = s32VolumeDb;
    MI_U8 u32ChnIdx;

    DBG_INFO(3178, "Dev%d Chn%d enter %s.\n", AoDevId, AoChn, __func__);
    DBG_INFO(3179, "Dev%d Chn%d s32VolumeDb[%d] eFading[%d].\n", AoDevId, AoChn, s32VolumeDb, eFading);

    MI_AO_CHECK_DEVID(3181, AoDevId);
    MI_AO_CHECK_CHNID(3182, AoChn);

    if ((s32VolumeDb < -60) || (s32VolumeDb > 30))
    {
        DBG_ERR(3186, "s32VolumeDb is out of range!!!\n Ao [-60, 30].\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }

    if (eFading > E_MI_AO_GAIN_FADING_64_SAMPLE)
    {
        DBG_ERR(3192, "eFading is out of range!!!\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(3198, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }


    if ((1 == _gastAoDevInfo[AoDevId].stDevAttr.u32ChnCnt)
        && ((E_MI_AUDIO_SOUND_MODE_MONO == _gastAoDevInfo[AoDevId].stDevAttr.eSoundmode)
            || (E_MI_AUDIO_SOUND_MODE_STEREO == _gastAoDevInfo[AoDevId].stDevAttr.eSoundmode)))
    {
        for (u32ChnIdx = 0; u32ChnIdx < MI_AO_MAX_CHN_NUM; u32ChnIdx++)
        {
            s32Ret = MHAL_AUDIO_SetGainOut(AoutDevId, s16Gain, u32ChnIdx, eFading);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR(3211, "Dev%d Chn%d failed to call MHAL_AUDIO_SetGainOut!!!, error number:%d.\n", AoDevId, u32ChnIdx, s32Ret);
                return MI_AO_ERR_BUSY;
            }
            else
            {
                DBG_INFO(3217, "Dev%d Chn%d MHAL_AUDIO_SetGainOut success.\n", AoDevId, u32ChnIdx);
            }
            _gastAoDevInfo[AoDevId].s32VolumeDb[u32ChnIdx] = s32VolumeDb;
        }
    }
    else
    {
        s32Ret = MHAL_AUDIO_SetGainOut(AoutDevId, s16Gain, AoChn, eFading);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(3228, "Dev%d Chn%d failed to call MHAL_AUDIO_SetGainOut!!!, error number:%d.\n", AoDevId, AoChn, s32Ret);
            return MI_AO_ERR_BUSY;
        }
        else
        {
            DBG_INFO(3234, "Dev%d Chn%d MHAL_AUDIO_SetGainOut success.\n", AoDevId, AoChn);
        }
        _gastAoDevInfo[AoDevId].s32VolumeDb[AoChn] = s32VolumeDb;
    }

    DBG_INFO(3240, "Dev%d Chn%d exit %s.\n", AoDevId, AoChn, __func__);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_GetVolume(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_S32 *ps32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(3257, "Dev%d Chn%d enter %s.\n", AoDevId, AoChn, __func__);

    MI_AO_CHECK_DEVID(3260, AoDevId);
    MI_AO_CHECK_CHNID(3261, AoChn);
    MI_AO_CHECK_POINTER(3262, ps32VolumeDb);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(3266, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    *ps32VolumeDb = _gastAoDevInfo[AoDevId].s32VolumeDb[AoChn];

    DBG_INFO(3272, "Dev%d Chn%d exit %s.\n", AoDevId, AoChn, __func__);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_SetLRVolume(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_S32 s32LeftVolumeDb, MI_S32 s32RightVolumeDb,
                              MI_AO_GainFading_e eFading)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_AUDIO_DEV AoutDevId = AoDevId;
    MS_S16 s16LeftGain       = s32LeftVolumeDb;
    MS_S16 s16RightGain      = s32RightVolumeDb;

    DBG_INFO(3297, "Dev%d enter %s.\n", AoDevId, __func__);
    DBG_INFO(3298, "Dev%d s32LeftVolumeDb[%d] s32RightVolumeDb[%d] eFading[%d].\n", AoDevId, s32LeftVolumeDb, s32RightVolumeDb, eFading);

    MI_AO_CHECK_DEVID(3300, AoDevId);

    if ((s32LeftVolumeDb < -60) || (s32LeftVolumeDb > 30) || (s32RightVolumeDb < -60) || (s32RightVolumeDb > 30))
    {
        DBG_ERR(3304, "Volume Db is out of range!!!\n Ao [-60, 30].\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }

    if (eFading > E_MI_AO_GAIN_FADING_64_SAMPLE)
    {
        DBG_ERR(3310, "eFading is out of range!!!\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(3316, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    s32Ret = MHAL_AUDIO_SetGainOut(AoutDevId, s16LeftGain, 0, eFading);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3323, "Dev%d left channel failed to call MHAL_AUDIO_SetGainOut!!!, error number:%d.\n", AoDevId, s32Ret);
        return MI_AO_ERR_BUSY;
    }
    else
    {
        DBG_INFO(3329, "Dev%d left channel MHAL_AUDIO_SetGainOut success.\n", AoDevId);
    }

    s32Ret = MHAL_AUDIO_SetGainOut(AoutDevId, s16RightGain, 1, eFading);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3335, "Dev%d right channel failed to call MHAL_AUDIO_SetGainOut!!!, error number:%d.\n", AoDevId, s32Ret);
        return MI_AO_ERR_BUSY;
    }
    else
    {
        DBG_INFO(3341, "Dev%d right channel MHAL_AUDIO_SetGainOut success.\n", AoDevId);
    }

    _gastAoDevInfo[AoDevId].s32VolumeDb[0] = s32LeftVolumeDb;
    _gastAoDevInfo[AoDevId].s32VolumeDb[1] = s32RightVolumeDb;

    DBG_INFO(3347, "Dev%d exit %s.\n", AoDevId, __func__);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_GetLRVolume(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_S32 *ps32LeftVolumeDb, MI_S32 *ps32RightVolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(3364, "Dev%d enter %s.\n", AoDevId, __func__);

    MI_AO_CHECK_DEVID(3367, AoDevId);
    MI_AO_CHECK_POINTER(3368, ps32LeftVolumeDb);
    MI_AO_CHECK_POINTER(3369, ps32RightVolumeDb);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(3375, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    *ps32LeftVolumeDb  = _gastAoDevInfo[AoDevId].s32VolumeDb[0];
    *ps32RightVolumeDb = _gastAoDevInfo[AoDevId].s32VolumeDb[1];

    DBG_INFO(3382, "Dev%d exit %s.\n", AoDevId, __func__);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_SetMute(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_BOOL bEnable)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(3400, "Dev%d Chn%d enter %s.\n", AoDevId, AoChn, __func__);
    DBG_INFO(3401, "Dev%d Chn%d bEnable[%d].\n", AoDevId, AoChn, bEnable);

    MI_AO_CHECK_DEVID(3404, AoDevId);
    MI_AO_CHECK_CHNID(3405, AoChn);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(3409, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bMuteEnable = bEnable;

    s32Ret = MHAL_AUDIO_AmpEnable(!bEnable, AoChn);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3419, "Dev%d Chn%d failed to set amp gpio.\n", AoDevId, AoChn);
    }
    else
    {
        DBG_INFO(3423, "Dev%d Chn%d MHAL_AUDIO_AmpEnable.\n", AoDevId, AoChn);
    }

    DBG_INFO(3426, "Dev%d Chn%d exit __func__.\n", AoDevId, AoChn, __func__);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_GetMute(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_BOOL *pbEnable)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(3443, "Dev%d Chn%d enter %s.\n", AoDevId, AoChn, __func__);

    MI_AO_CHECK_DEVID(3446, AoDevId);
    MI_AO_CHECK_CHNID(3447, AoChn);
    MI_AO_CHECK_POINTER(3448, pbEnable);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(3452, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    *pbEnable = _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bMuteEnable;

    DBG_INFO(3458, "Dev%d Chn%d exit %s.\n", AoDevId, AoChn, __func__);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_ClrPubAttr(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(3473, "Dev%d enter %s.\n", AoDevId, __func__);

    MI_AO_CHECK_DEVID(3476, AoDevId);

    if (FALSE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(3480, "Dev%d has been enable!!!\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    _gastAoDevInfo[AoDevId].bDevAttrSet = FALSE;
    memset(&_gastAoDevInfo[AoDevId].stDevAttr, 0, sizeof(MI_AUDIO_Attr_t));

    DBG_INFO(3487, "Dev%d exit %s.\n", AoDevId, __func__);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_SendFrame(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_Frame_t *pstData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    void *pvTmpBuff;
    MI_S16 *ps16TmpBuf;
    MHAL_AUDIO_DEV AoutDevId       = AoDevId;
    _MI_AO_DevInfo_t *pstAoDevInfo = &_gastAoDevInfo[AoDevId];
    MI_U32 u32DmaBusySize, u32DmaFreeSize;
    MI_S32 s32WriteActualSize;
    MI_U32 u32BitWidthByte;
    MI_U32 u32AoStartThreshold  = 0;
    MI_U32 *pu32WriteTotalFrmCnt = &pstAoDevInfo->u32WriteTotalFrmCnt;
    MI_U32 *pu32StartWriteSize   = &pstAoDevInfo->u32StartWriteSize;
    MI_U64 *pu64GetTotalSize     = &pstAoDevInfo->u64GetTotalSize;
    MI_BOOL bXrun;
    MI_U32 u32StartTimes = 0, u32WriteTimes = 0;
    MI_U32 u32ChnIdx, u32ChnCnt;
    MI_U32 u32SampleIndex, u32SampleCount;

    MI_AO_CHECK_DEVID(3523, AoDevId);
    MI_AO_CHECK_CHNID(3524, AoChn);
    MI_AO_CHECK_POINTER(3525, pstData);

    pvTmpBuff = pstAoDevInfo->pVirTmpBufAddr;
    u32ChnCnt = pstAoDevInfo->stDevAttr.u32ChnCnt;
    DBG_INFO(3510, "Dev%d Chn%d enter %s.\n", AoDevId, AoChn, __func__);

    MI_AO_TRANS_BITWIDTH_TO_BYTE(3512, pstAoDevInfo->stDevAttr.eBitwidth, u32BitWidthByte);
    if (E_MI_AUDIO_SOUND_MODE_MONO == pstAoDevInfo->stDevAttr.eSoundmode)
    {
        u32AoStartThreshold = pstAoDevInfo->stDevAttr.u32PtNumPerFrm * u32BitWidthByte * u32ChnCnt;
    }
    else if (E_MI_AUDIO_SOUND_MODE_STEREO == pstAoDevInfo->stDevAttr.eSoundmode)
    {
        u32AoStartThreshold = pstAoDevInfo->stDevAttr.u32PtNumPerFrm * u32BitWidthByte * u32ChnCnt * 2;
    }

    if (FALSE == _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(3529, "Dev%d has not been enable!!!\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (FALSE == _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(3535, "Dev%d Chn%d has not been enable!!!\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (NULL == pvTmpBuff)
    {
        DBG_ERR(3541, "NULL Pointer\n");
        return MI_AO_ERR_NULL_PTR;
    }

    if (pstData->u32Len[0] > pstAoDevInfo->u32TmpBufferSize)
    {
        DBG_ERR(3623, "Data size[%u] > buffer size[%u]\n", pstData->u32Len[0], pstAoDevInfo->u32TmpBufferSize);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }

    if ((MI_U32)pstData->apVirAddr[0] >= PAGE_OFFSET)
    {
        memcpy(pvTmpBuff, pstData->apVirAddr[0], pstData->u32Len[0]);
    }
    else
    {
        CamOsCopyFromUpperLayer(pvTmpBuff, pstData->apVirAddr[0], pstData->u32Len[0]);
    }

    MI_AO_CHECK_XRUN(3569, AoutDevId);

    if ((1 == pstAoDevInfo->stDevAttr.u32ChnCnt)
        && ((E_MI_AUDIO_SOUND_MODE_MONO == pstAoDevInfo->stDevAttr.eSoundmode)
            || (E_MI_AUDIO_SOUND_MODE_STEREO == pstAoDevInfo->stDevAttr.eSoundmode)))
    {
        if (TRUE == _gastAoDevInfo[AoDevId].astChanInfo[0].bMuteEnable)
        {
            memset(pvTmpBuff, 0, pstData->u32Len[0]);
        }
    }
    else if ((2 == pstAoDevInfo->stDevAttr.u32ChnCnt) && (E_MI_AUDIO_SOUND_MODE_MONO == pstAoDevInfo->stDevAttr.eSoundmode))
    {
        ps16TmpBuf     = (MI_S16 *)pvTmpBuff;
        u32SampleCount = pstData->u32Len[0] / 2;
        for (u32SampleIndex = 0; u32SampleIndex < u32SampleCount; u32SampleIndex += 2)
        {
            for (u32ChnIdx = 0; u32ChnIdx < u32ChnCnt; u32ChnIdx++)
            {
                if (TRUE == _gastAoDevInfo[AoDevId].astChanInfo[u32ChnIdx].bMuteEnable)
                {
                    ps16TmpBuf[u32SampleIndex + u32ChnIdx] = 0;
                }
            }
        }
    }

    MI_AO_CHECK_XRUN(3602, AoutDevId);

    s32Ret = MHAL_AUDIO_GetPcmOutCurrDataLen(AoutDevId, &u32DmaBusySize);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(3616, "Dev%d Chn%d failed to call MHAL_AUDIO_GetPcmOutCurrDataLen!!!, error number:%d.\n", AoDevId, AoChn, s32Ret);
        return MI_AO_ERR_BUSY;
    }

    u32DmaFreeSize = pstAoDevInfo->u32DmaBufferSize - u32DmaBusySize;
    if (u32DmaFreeSize < pstData->u32Len[0])
    {
        DBG_ERR(3623, "DMA has not enough free size!!!, Dma free size[%u], Data size[%u]\n", u32DmaFreeSize, pstData->u32Len[0]);
        return MI_AO_ERR_NOBUF;
    }

    MI_AO_CHECK_XRUN(3630, AoutDevId);

    while (1)
    {
        s32WriteActualSize = MHAL_AUDIO_WriteDataOut(AoutDevId, pvTmpBuff, pstData->u32Len[0], TRUE);
        if (s32WriteActualSize >= 0)
        {
            *pu64GetTotalSize += s32WriteActualSize;
            if (*pu32StartWriteSize < u32AoStartThreshold)
            {
                *pu32StartWriteSize += s32WriteActualSize;
                if (*pu32StartWriteSize >= u32AoStartThreshold)
                {
                    while (MI_SUCCESS != MHAL_AUDIO_StartPcmOut(AoutDevId))
                    {
                        DBG_ERR(3660, "Dev %d Try to start pcm out again!!!\n", AoDevId);
                        pstAoDevInfo->bStartPcmOut = FALSE;
                        if (++u32StartTimes >= MI_AO_START_RETRY_TIMES)
                        {
                            *pu32StartWriteSize = 0;
                            return MI_AO_ERR_BUSY;
                        }
                    }
                    pstAoDevInfo->bStartPcmOut = TRUE;
                    DBG_INFO(3655, "Dev%d Strat pcm out success!!!\n", AoDevId);
                }
            }
            *pu32WriteTotalFrmCnt += 1;

            if (TRUE == _gastAoDumpPcmInfo[AoDevId].bDumpEnable)
            {
                _MI_AO_WriteFilePcm(&_gastAoDumpPcmInfo[AoDevId], (MI_S8 *)pvTmpBuff, s32WriteActualSize);
            }
            break;
        }
        else if (-2 == s32WriteActualSize)
        {
            DBG_ERR(3692, "Dma buffer is full!!!\n");
            return MI_AO_ERR_NOBUF;
        }
        else
        {
            MI_AO_CHECK_XRUN(3700, AoutDevId);
            if (TRUE != bXrun)
            {
                DBG_ERR(3700, "Dev%d Chn%d failed to write the DMA buffer.\n", AoDevId, AoChn);
                return MI_AO_ERR_BUSY;
            }
            if (++u32WriteTimes >= MI_AO_WRITE_RETRY_TIMES)
            {
                return MI_AO_ERR_BUSY;
            }
        }
    }

    DBG_INFO(3708, "Dev%d Chn%d exit %s.\n", AoDevId, AoChn, __func__);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_GetAoStartPts(MI_AUDIO_DEV AoDevId, MI_U64 *pu64StartPts)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(3716, AoDevId);
    MI_AO_CHECK_POINTER(3717, pu64StartPts);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_ReadAoData(MI_AUDIO_DEV AoDevId, MI_U8 *pu8Buff, MI_U32 u32Count)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(3726, AoDevId);
    MI_AO_CHECK_POINTER(3727, pu8Buff);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_LseekAoData(MI_AUDIO_DEV AoDevId, MI_S64 s64Offset, MI_S32 s32Origin)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(3736, AoDevId);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_SetChnParam(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bEnableGainSetting;

    DBG_INFO(3756, "Dev%d Chn%d enter %s.\n", AoDevId, AoChn, __func__);

    MI_AO_CHECK_DEVID(3759, AoDevId);
    MI_AO_CHECK_CHNID(3760, AoChn);
    MI_AO_CHECK_POINTER(3761, pstChnParam);

    DBG_INFO(3763, "Dev%d Chn%d bEnableGainSet[%d] s16Gain[%d] eFading[%d].\n", AoDevId, AoChn, pstChnParam->stChnGain.bEnableGainSet,
             pstChnParam->stChnGain.s16Gain, pstChnParam->stChnGain.eFading);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(3769, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    bEnableGainSetting = pstChnParam->stChnGain.bEnableGainSet;
    if (TRUE == bEnableGainSetting)
    {
        if ((pstChnParam->stChnGain.s16Gain < -60) || (pstChnParam->stChnGain.s16Gain > 30))
        {
            DBG_ERR(3779, "Dev%d gain[%d] is illegal, only support -60~30dB!!!\n", AoDevId, pstChnParam->stChnGain.s16Gain);
            return MI_AO_ERR_ILLEGAL_PARAM;
        }

        if (pstChnParam->stChnGain.eFading > E_MI_AO_GAIN_FADING_64_SAMPLE)
        {
            DBG_ERR(3786, "Dev%d eFading[%d] is out of range!!!\n", AoDevId, pstChnParam->stChnGain.eFading);
            return MI_AO_ERR_ILLEGAL_PARAM;
        }

        s32Ret = MHAL_AUDIO_SetGainOut(AoDevId, pstChnParam->stChnGain.s16Gain, AoChn, pstChnParam->stChnGain.eFading);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(3794, "Failure to set gain out!!!\n");
            return MI_AO_ERR_BUSY;
        }
        else
        {
            DBG_INFO(3799, "Dev%d Chn%d MHAL_AUDIO_SetGainOut success.\n", AoDevId, AoChn);
        }

        _gastAoDevInfo[AoDevId].s32VolumeDb[AoChn]                         = pstChnParam->stChnGain.s16Gain;
        _gastAoDevInfo[AoDevId].stChnParam[AoChn].stChnGain.bEnableGainSet = pstChnParam->stChnGain.bEnableGainSet;
        _gastAoDevInfo[AoDevId].stChnParam[AoChn].stChnGain.s16Gain        = pstChnParam->stChnGain.s16Gain;
    }

    DBG_INFO(3807, "Dev%d Chn%d exit %s.\n", AoDevId, AoChn, __func__);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_GetChnParam(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_INFO(3826, "Dev%d Chn%d enter %s.\n", AoDevId, AoChn, __func__);

    MI_AO_CHECK_DEVID(3829, AoDevId);
    MI_AO_CHECK_CHNID(3830, AoChn);
    MI_AO_CHECK_POINTER(3831, pstChnParam);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(3835, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    memcpy(pstChnParam, &_gastAoDevInfo[AoDevId].stChnParam[AoChn], sizeof(MI_AO_ChnParam_t));

    DBG_INFO(3842, "Dev%d Chn%d exit %s.\n", AoDevId, AoChn, __func__);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_SetSrcGain(MI_AUDIO_DEV AoDevId, MI_S32 s32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_AUDIO_DEV AoutDevId = AoDevId;
    MS_S16 s16Gain           = s32VolumeDb;
    MI_U8 u32ChnIdx;

    DBG_INFO(3862, "Dev%d enter %s.\n", AoDevId, __func__);
    DBG_INFO(3863, "Dev%d s32VolumeDb[%d].\n", AoDevId, s32VolumeDb);

    MI_AO_CHECK_DEVID(3865, AoDevId);

    if ((s32VolumeDb < -60) || (s32VolumeDb > 30))
    {
        DBG_ERR(3869, "s32VolumeDb is out of range!!!\n Ao [-60, 30].\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(3875, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    for (u32ChnIdx = 0; u32ChnIdx < MI_AO_MAX_CHN_NUM; u32ChnIdx++)
    {
        s32Ret = MHAL_AUDIO_SetSrcGain(AoutDevId, s16Gain, u32ChnIdx);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(3884, "Dev%d Chn%d failed to call MHAL_AUDIO_SetGainOut!!!, error number:%d.\n", AoDevId, u32ChnIdx, s32Ret);
            return MI_AO_ERR_BUSY;
        }
    }

    DBG_INFO(3890, "Dev%d exit %s.\n", AoDevId, __func__);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_GetChipDevNum(MI_U8 *pu8ChipDevNum)
{
    MI_S32 s32Ret = MI_SUCCESS;

    *pu8ChipDevNum = MI_AO_MAX_DEV_NUM;
    return s32Ret;
}

MI_S32 MI_AO_IMPL_SetDevMmaBufAddr(MI_AUDIO_DEV AoDevId, MI_BOOL bIsDualOs, MI_U64 u64DevMmaBufAddr)
{
    DBG_INFO(3917, "Dev%d enter %s.\n", AoDevId, __func__);

    MI_AO_CHECK_DEVID(3919, AoDevId);

    if (bIsDualOs)
    {
        _gastAoDevInfo[AoDevId].u64DevMmaBufAddr = u64DevMmaBufAddr;
    }

    DBG_INFO(3925, "Dev%d exit %s.\n", AoDevId, __func__);
    return MI_SUCCESS;
}
