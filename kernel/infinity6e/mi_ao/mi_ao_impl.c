#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/slab.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/jiffies.h>
#include <linux/interrupt.h>
#include <linux/seq_file.h>
#include <linux/moduleparam.h>
#include <linux/err.h>
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_ao_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_ao_datatype_internal.h"
#include "mi_syscfg_datatype.h"
#include "mhal_audio_datatype.h"
#include "mi_print.h"
#include "mhal_audio.h"
#include "mi_syscfg.h"
#include "mi_sys_debug.h"

#define MI_AO_CHECK_DEVID(line, AoDevId)                                         \
    if ((AoDevId) < 0 || (AoDevId) >= MI_AO_MAX_DEV_NUM)                         \
    {                                                                            \
        DBG_ERR(line, "AoDevId is invalid! AoDevId = %u.\n", AoDevId);           \
        return MI_AO_ERR_INVALID_DEVID;                                          \
    }
#define MI_AO_CHECK_CHNID(line, AoChn)                                           \
    if ((AoChn) < 0 || (AoChn) >= MI_AO_MAX_CHN_NUM)                             \
    {                                                                            \
        DBG_ERR(line, "Aochn is invalid! Aochn = %u.\n", AoChn);                 \
        return MI_AO_ERR_INVALID_CHNID;                                          \
    }
#define MI_AO_CHECK_POINTER(line, ptr)                                \
    if (NULL == (ptr))                                                \
    {                                                                 \
        DBG_ERR(line, "Invalid parameter! NULL pointer.\n");          \
        return MI_AO_ERR_NULL_PTR;                                    \
    }
#define MI_AO_MAX_DEV_NUM (2)
#define MI_AO_MAX_CHN_NUM (2)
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

MI_S32 MHAL_AUDIO_DeInit(void);

static MI_S32 _MI_AO_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_AO_IMPL_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_AO_IMPL_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_AO_IMPL_OnDumpOutputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_AO_IMPL_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_AO_ProcSetAoMute(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AO_ProcSetAoVolume(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AO_ProcSetAoSrcVolume(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AO_WriteFilePcm(_MI_AO_DumpPcmInfo_t *pstDumpInfo, MI_S8 *ps8Buff, MI_U32 u32Len);
static MI_S32 _MI_AO_ProcDumpPcm(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AO_CreateDevice(MI_AUDIO_DEV AoDevId);
static MI_S32 _MI_AO_DestroyDevice(MI_AUDIO_DEV AoDevId);
MI_S32 MI_AO_IMPL_UpdateQueueStatus(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, _MI_AO_IMPL_QueueInfo_t *pstQueueInfo);
static MI_S32 _MI_AO_IMPL_InitData(_MI_AO_DevInfo_t *pstData, MI_AUDIO_DEV AoDevId);
MI_S32 _MI_AO_Init(void);
MI_S32 _MI_AO_DeInit(void);
static MI_S32 _MI_AO_IMPL_InitMhal(MI_AUDIO_DEV AoDevId);
static MI_S32 _MI_AO_IMPL_DeinitMhal(MI_AUDIO_DEV AoDevId);
static MI_S32 _MI_AO_IMPL_AllocDmaBuffer(MI_AUDIO_DEV AoDevId);
static MI_S32 _MI_AO_IMPL_FreeDmaBuffer(MI_AUDIO_DEV AoDevId);
static MI_S32 _MI_AO_IMPL_AllocTmpBuffer(MI_AUDIO_DEV AoDevId);
static MI_S32 _MI_AO_IMPL_FreeTmpBuffer(MI_AUDIO_DEV AoDevId);
MI_BOOL _MI_AO_CheckChannelCount(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr);
MI_S32 MI_AO_IMPL_SetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr);
MI_S32 MI_AO_IMPL_GetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr);
MI_S32 MI_AO_IMPL_Enable(MI_AUDIO_DEV AoDevId);
MI_S32 MI_AO_IMPL_Disable(MI_AUDIO_DEV AoDevId);
MI_S32 MI_AO_IMPL_EnableChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
MI_S32 MI_AO_IMPL_DisableChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
MI_S32 MI_AO_IMPL_PauseChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
MI_S32 MI_AO_IMPL_ResumeChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
MI_S32 MI_AO_IMPL_ClearChnBuf(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
MI_S32 MI_AO_IMPL_QueryChnStat(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnState_t *pstStatus);
MI_S32 MI_AO_IMPL_SetVolume(MI_AUDIO_DEV AoDevId, MI_S32 s32VolumeDb);
MI_S32 MI_AO_IMPL_GetVolume(MI_AUDIO_DEV AoDevId, MI_S32 *ps32VolumeDb);
MI_S32 MI_AO_IMPL_SetMute(MI_AUDIO_DEV AoDevId, MI_BOOL bEnable);
MI_S32 MI_AO_IMPL_GetMute(MI_AUDIO_DEV AoDevId, MI_BOOL *pbEnable);
MI_S32 MI_AO_IMPL_ClrPubAttr(MI_AUDIO_DEV AoDevId);
MI_S32 MI_AO_IMPL_SendFrame(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_Frame_t *pstData);
MI_S32 MI_AO_IMPL_GetAoStartPts(MI_AUDIO_DEV AoDevId, MI_U64 *pu64StartPts);
MI_S32 MI_AO_IMPL_ReadAoData(MI_AUDIO_DEV AoDevId, MI_U8 *pu8Buff, MI_U32 u32Count);
MI_S32 MI_AO_IMPL_LseekAoData(MI_AUDIO_DEV AoDevId, MI_S64 s64Offset, MI_S32 s32Origin);
MI_S32 MI_AO_IMPL_SetChnParam(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnParam_t *pstChnParam);
MI_S32 MI_AO_IMPL_GetChnParam(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnParam_t *pstChnParam);
MI_S32 MI_AO_IMPL_SetSrcGain(MI_AUDIO_DEV AoDevId, MI_S32 s32VolumeDb);
MI_S32 MI_AO_IMPL_GetChipDevNum(MI_U8 *pu8ChipDevNum);
MI_S32 MI_AO_IMPL_EnableReSmp(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_SampleRate_e eInSampleRate);
MI_S32 MI_AO_IMPL_DisableReSmp(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
MI_S32 MI_AO_IMPL_SetVqeAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_VqeConfig_t *pstVqeConfig);
MI_S32 MI_AO_IMPL_EnableVqe(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
MI_S32 MI_AO_IMPL_DisableVqe(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
MI_S32 MI_AO_IMPL_SetAdecAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_AdecConfig_t *pstAdecConfig);
MI_S32 MI_AO_IMPL_EnableAdec(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);
MI_S32 MI_AO_IMPL_DisableAdec(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);

struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *);
struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);

int DmaBufferSize;
module_param(DmaBufferSize, int, 0644);

static _MI_AO_DevInfo_t _gastAoDevInfo[2];

static _MI_AO_TimerInfo_t _gastAoTimerInfo[2];

static _MI_AO_DumpPcmInfo_t _gastAoDumpPcmInfo[2];

static MI_S32 _MI_AO_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bSyncClock;
    _MI_AO_DevInfo_t *pstAoDevInfo = (_MI_AO_DevInfo_t *)pUsrData;
    MI_U8 szWorkMode[15] = "\0";
    MI_U8 szBitWidth[15] = "\0";
    MI_U8 szSoundMode[15] = "\0";
    MI_U8 szI2sFmt[15] = {0};
    MI_U8 szI2sMclk[15] = "\0";
    MI_U8 sZDevName[15] = "\0";
    MI_U8 u8I2sBitWidth[15] = "\0";
    MI_U32 u32TdmSlots;
    MI_U32 u32AttrSampleRate = pstAoDevInfo->stDevAttr.eSamplerate;
    MI_BOOL bMuteEnable      = pstAoDevInfo->bMuteEnable;
    MI_S32 *ps32VolumeDb     = pstAoDevInfo->s32VolumeDb;
    MI_U32 u32PtNumPerFrm    = pstAoDevInfo->stDevAttr.u32PtNumPerFrm;
    MI_BOOL bStartPcmOut     = pstAoDevInfo->bStartPcmOut;
    MI_U32 u32ChnCnt         = _gastAoDevInfo[u32DevId].stDevAttr.u32ChnCnt;

    switch (u32DevId)
    {
        case 0:
            strcpy(sZDevName, "LineOut");
            break;
        case 1:
            strcpy(sZDevName, "I2sTx");
            break;
        case 2:
            strcpy(sZDevName, "Hdmi");
            break;
        case 3:
            strcpy(sZDevName, "Hdmi+LineOut");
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

    handle.OnPrintOut(handle, "\n======================================Private AO%d Info ======================================\n", u32DevId);
    handle.OnPrintOut(handle, "-----Start AO Dev%d Attr------------------------------------------------------------------------\n", u32DevId);
    handle.OnPrintOut(handle, "AoDev         SampR  BitWidth  SondMod  PtNumPerFrm  bMute  VolumeDb     bStartPcmOut  ChnCnt\n");
    handle.OnPrintOut(handle, "%-12s  %-5d  %-8s  %-7s  %-11d  %-5d  (%-4d,%-4d)  %-12d  %6d\n", sZDevName, u32AttrSampleRate, szBitWidth,
                      szSoundMode, u32PtNumPerFrm, bMuteEnable, ps32VolumeDb[0], ps32VolumeDb[1], bStartPcmOut, u32ChnCnt);
    handle.OnPrintOut(handle, "I2sMode  I2sMclk    I2sFmt  bI2sSync   TdmSlots   I2sBitWidth\n");
    handle.OnPrintOut(handle, "%-7s  %-7s  %-8s  %-8d   %-8d   %-11s\n\n", szWorkMode, szI2sMclk, szI2sFmt, bSyncClock, u32TdmSlots,
                      u8I2sBitWidth);
    handle.OnPrintOut(handle, "-----End AO Dev%d Attr--------------------------------------------------------------------------\n", u32DevId);
    handle.OnPrintOut(handle, "\n");

    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret                              = MI_SUCCESS;
    _MI_AO_DevInfo_t *pstAoDevInfo             = (_MI_AO_DevInfo_t *)pUsrData;
    _MI_AO_ChanInfo_t *pstChanInfo             = &pstAoDevInfo->astChanInfo[0];
    MI_AO_CHN AoChn                            = pstChanInfo->s32ChnId;
    _MI_AO_IMPL_QueueInfo_t *pstAoUsrQueueInfo = &pstChanInfo->stUsrQueueInfo;
    MI_U64 u64RunTime;
    MI_U64 u64GetTotalSize;
    MI_U32 u32WriteTotalFrmCnt;
    CamOsTimespec_t stAoHwCurrentTime;
    MI_U8 sZDevName[15]                   = "\0";
    MI_U8 szSoundMode[15]                 = {0};
    MI_U8 szAnrSpeed[15]                  = "\0";
    MI_U8 szAdecMode[15]                  = "\0";
    MI_U8 szAdecType[15]                  = "\0";
    MI_BOOL bResampleEnable               = pstChanInfo->bResampleEnable;
    MI_AUDIO_SampleRate_e eInResampleRate = pstChanInfo->eInResampleRate;
    MI_U32 u32OutSampleRate               = pstAoDevInfo->stDevAttr.eSamplerate;
    MI_BOOL bVqeEnable                    = pstChanInfo->bVqeEnable;
    MI_AO_VqeConfig_t *pstAoVqeConfig     = &pstChanInfo->stAoVqeConfig;
    MI_BOOL bAdecEnable                   = pstChanInfo->bAdecEnable;
    MI_AO_AdecConfig_t *pstAoAdecConfig   = &pstChanInfo->stAoAdecConfig;
    MI_U32 i;

    switch (u32DevId)
    {
        case 0:
            strcpy(sZDevName, "LineOut");
            break;
        case 1:
            strcpy(sZDevName, "I2sTx");
            break;
        case 2:
            strcpy(sZDevName, "Hdmi");
            break;
        case 3:
            strcpy(sZDevName, "Hdmi+LineOut");
            break;
        default:
            strcpy(sZDevName, "default");
            break;
    }

    if (E_MI_AUDIO_NR_SPEED_LOW == pstAoVqeConfig->stAnrCfg.eNrSpeed)
    {
        strcpy(szAnrSpeed, "speed-low");
    }
    else if (E_MI_AUDIO_NR_SPEED_MID == pstAoVqeConfig->stAnrCfg.eNrSpeed)
    {
        strcpy(szAnrSpeed, "speed-mid");
    }
    else if (E_MI_AUDIO_NR_SPEED_HIGH == pstAoVqeConfig->stAnrCfg.eNrSpeed)
    {
        strcpy(szAnrSpeed, "speed-high");
    }
    else
    {
        strcpy(szAnrSpeed, "speed-notset");
    }

    switch (pstAoAdecConfig->eAdecType)
    {
        case E_MI_AUDIO_ADEC_TYPE_G711A:
            strcpy(szAdecType, "g711a");
            break;
        case E_MI_AUDIO_ADEC_TYPE_G711U:
            strcpy(szAdecType, "g711u");
            break;
        case E_MI_AUDIO_ADEC_TYPE_G726:
            strcpy(szAdecType, "g726");
            switch (pstAoAdecConfig->stAdecG726Cfg.eG726Mode)
            {
                case E_MI_AUDIO_G726_MODE_16:
                    strcpy(szAdecMode, "g726_16");
                    break;
                case E_MI_AUDIO_G726_MODE_24:
                    strcpy(szAdecMode, "g726_24");
                    break;
                case E_MI_AUDIO_G726_MODE_32:
                    strcpy(szAdecMode, "g726_32");
                    break;
                case E_MI_AUDIO_G726_MODE_40:
                    strcpy(szAdecMode, "g726_40");
                    break;
                default:
                    strcpy(szAdecMode, "notset");
                    break;
            }
            break;
        default:
            strcpy(szAdecType, "notset");
            break;
    }

    switch (pstAoAdecConfig->stAdecG711Cfg.eSoundmode)
    {
        case E_MI_AUDIO_SOUND_MODE_MONO:
            strcpy(szSoundMode, "mono");
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            strcpy(szSoundMode, "stereo");
            break;
        default:
            strcpy(szSoundMode, "notset");
            break;
    }

    CamOsGetMonotonicTime(&stAoHwCurrentTime);
    u64RunTime          = stAoHwCurrentTime.nSec - pstAoDevInfo->u64StartTime;
    u64GetTotalSize     = pstAoDevInfo->u64GetTotalSize;
    u32WriteTotalFrmCnt = pstAoDevInfo->u32WriteTotalFrmCnt;

    handle.OnPrintOut(handle, "-----Start AO CHN%d STATUS----------------------------------------------------------------------\n", AoChn);
    handle.OnPrintOut(handle, "AoDev         AoChn  bReSmp  InSampR  OutSampR \n");
    handle.OnPrintOut(handle, "%-12s  %-5d  %-6d  %-7d  %-8d \n", sZDevName, AoChn, bResampleEnable, eInResampleRate, u32OutSampleRate);
    handle.OnPrintOut(handle, "AoDev         AoChn  TotalFrmCnt    TotalSize      RunTime\n");
    handle.OnPrintOut(handle, "%-12s  %-5d  %-13d  %-13lld  %-13lld\n", sZDevName, AoChn, u32WriteTotalFrmCnt, u64GetTotalSize, u64RunTime);
    handle.OnPrintOut(handle, "-----Start AO CHN%d Usr Queue STATUS------------------------------------------------------------\n", AoChn);
    handle.OnPrintOut(handle, "AoDev         AoChn  MaxSize  RemainSize  TotalSize      RunTime\n");
    handle.OnPrintOut(handle, "%-12s  %-5d  %-7d  %-10d  %-13lld  %-13lld\n", sZDevName, AoChn, pstAoUsrQueueInfo->s32Max,
                      pstAoUsrQueueInfo->s32Size, pstAoUsrQueueInfo->u64GetTotalSize, pstAoUsrQueueInfo->u64RunTime);
    handle.OnPrintOut(handle, "-----AO CHN%d Vqe STATUS------------------------------------------------------------------------\n", AoChn);
    handle.OnPrintOut(handle, "AoDev         AoChn  bVqe  WorkRate  PoiNum \n");
    handle.OnPrintOut(handle, "%-12s  %-5d  %-4d  %-8d  %-6d \n", sZDevName, AoChn, bVqeEnable, pstAoVqeConfig->s32WorkSampleRate,
                      pstAoVqeConfig->s32FrameSample);
    handle.OnPrintOut(handle, "-----AO CHN%d Anr STATUS------------------------------------------------------------------------\n", AoChn);
    handle.OnPrintOut(handle, "AoDev         AoChn  bAnr  AlgorithmMode  Speed       Intensity  SmoothLevel\n");
    handle.OnPrintOut(handle, "%-12s  %-5d  %-4d  %-13d  %-10s  %-9d  %-11d\n", sZDevName, AoChn, pstAoVqeConfig->bAnrOpen,
                      pstAoVqeConfig->stAnrCfg.eMode, szAnrSpeed, pstAoVqeConfig->stAnrCfg.u32NrIntensity,
                      pstAoVqeConfig->stAnrCfg.u32NrSmoothLevel);
    handle.OnPrintOut(handle, "-----AO CHN%d Eq TATUS--------------------------------------------------------------------------\n", AoChn);
    handle.OnPrintOut(handle, "AoDev         AoChn  bEq  AlgorithmMode  \n");
    handle.OnPrintOut(handle, "%-12s  %-5d  %-3d  %-13d  \n", sZDevName, AoChn, pstAoVqeConfig->bEqOpen, pstAoVqeConfig->stEqCfg.eMode);
    handle.OnPrintOut(handle, "EqGainDb:\n");
    for (i = 0; i < sizeof(pstAoVqeConfig->stEqCfg.s16EqGainDb) / sizeof(pstAoVqeConfig->stEqCfg.s16EqGainDb[0]); i++)
    {
        if ((i % 10 == 0) && (i != 0))
        {
            handle.OnPrintOut(handle, "\n");
        }
        handle.OnPrintOut(handle, "%-5d  ", pstAoVqeConfig->stEqCfg.s16EqGainDb[i]);
    }
    handle.OnPrintOut(handle, "\n");
    handle.OnPrintOut(handle, "-----AO CHN%d Hpf STATUS------------------------------------------------------------------------\n", AoChn);
    handle.OnPrintOut(handle, "AoDev         AoChn  bHpf  AlgorithmMode  HpfFreq  \n");
    handle.OnPrintOut(handle, "%-12s  %-5d  %-4d  %-13d  %-7d  \n", sZDevName, AoChn, pstAoVqeConfig->bHpfOpen,
                      pstAoVqeConfig->stHpfCfg.eMode, pstAoVqeConfig->stHpfCfg.eHpfFreq);
    handle.OnPrintOut(handle, "-----AO CHN%d Agc STATUS------------------------------------------------------------------------\n", AoChn);
    handle.OnPrintOut(handle, "AoDev         AoChn  bAgc  AlgorithmMode  AttackTime  ReleaseTime  DropGainMax  \n");
    handle.OnPrintOut(handle, "%-12s  %-5d  %-4d  %-13d  %-10d  %-11d  %-11d   \n", sZDevName, AoChn, pstAoVqeConfig->bAgcOpen,
                      pstAoVqeConfig->stAgcCfg.eMode, pstAoVqeConfig->stAgcCfg.u32AttackTime, pstAoVqeConfig->stAgcCfg.u32ReleaseTime,
                      pstAoVqeConfig->stAgcCfg.u32DropGainMax);
    handle.OnPrintOut(handle, "Input Compression ratio:\n");
    for (i = 0; i < 5; i++)
    {
        handle.OnPrintOut(handle, "%-5d  ", pstAoVqeConfig->stAgcCfg.s16Compression_ratio_input[i]);
    }
    handle.OnPrintOut(handle, "\n");
    handle.OnPrintOut(handle, "Output Compression ratio:\n");
    for (i = 0; i < 5; i++)
    {
        handle.OnPrintOut(handle, "%-5d  ", pstAoVqeConfig->stAgcCfg.s16Compression_ratio_output[i]);
    }
    handle.OnPrintOut(handle, "\n");
    handle.OnPrintOut(handle, "GainInit  GainMin  GainMax  NoiseGateAttenuationDb  NoiseGateDb  TargetLevelDb  \n");
    handle.OnPrintOut(handle, "%-8d  %-7d  %-7d  %-22d  %-11d  %-13d  \n", pstAoVqeConfig->stAgcCfg.stAgcGainInfo.s32GainInit,
                      pstAoVqeConfig->stAgcCfg.stAgcGainInfo.s32GainMin, pstAoVqeConfig->stAgcCfg.stAgcGainInfo.s32GainMax,
                      pstAoVqeConfig->stAgcCfg.u32NoiseGateAttenuationDb, pstAoVqeConfig->stAgcCfg.s32NoiseGateDb,
                      pstAoVqeConfig->stAgcCfg.s32TargetLevelDb);
    handle.OnPrintOut(handle, "-----AO CHN%d Adec STATUS-----------------------------------------------------------------------\n", AoChn);
    if (E_MI_AUDIO_ADEC_TYPE_G726 == pstAoAdecConfig->eAdecType)
    {
        handle.OnPrintOut(handle, "AoDev         AoChn    Type       Mode    SondMod      SampR \n");
        handle.OnPrintOut(handle, "%-12s  %-5d    %-4s    %-4s    %-7s      %-5d \n", sZDevName, AoChn, szAdecType, szAdecMode, szSoundMode,
                          pstAoAdecConfig->stAdecG726Cfg.eSamplerate);
    }
    else
    {
        handle.OnPrintOut(handle, "AoDev         AoChn  bAdec     Type    SondMod    SampR\n");
        handle.OnPrintOut(handle, "%-12s  %-5d  %-5d    %-4s    %-7s    %-5d\n", sZDevName, AoChn, bAdecEnable, szAdecType, szSoundMode,
                          pstAoAdecConfig->stAdecG711Cfg.eSamplerate);
    }
    handle.OnPrintOut(handle, "-----End AO Chn%d STATUS------------------------------------------------------------------------\n", AoChn);

    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    return 0;
}

static MI_S32 _MI_AO_IMPL_OnDumpOutputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    return 0;
}

static MI_S32 _MI_AO_IMPL_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_SYS_BUG_ON(738, handle.OnPrintOut == NULL);
    handle.OnPrintOut(handle, "set_ao_mute [ON/on/1, OFF/off/0];        Enable/Disable AO mute.\n");
    handle.OnPrintOut(handle, "set_ao_volume [ChnID] [-60 ~ 30dB];      Set AO volume.\n");
    handle.OnPrintOut(handle, "set_ao_src_volume [ChnID] [-60 ~ 30dB];  Set AO Src volume.\n");
    handle.OnPrintOut(handle, "dump [Path] [FrameCount];                Dump pcm data\n");
    return s32Ret;
}

static MI_S32 _MI_AO_ProcSetAoMute(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret                  = MI_SUCCESS;
    _MI_AO_DevInfo_t *pstAoDevInfo = (_MI_AO_DevInfo_t *)pUsrData;

    MI_SYS_BUG_ON(760, handle.OnPrintOut == NULL);

    if (argc == 2)
    {
        if ((0 == strcmp(argv[1], "ON")) || (0 == strcmp(argv[1], "on")) || (0 == strcmp(argv[1], "1")))
        {
            pstAoDevInfo->bMuteEnable = TRUE;
        }
        else if ((0 == strcmp(argv[1], "OFF")) || (0 == strcmp(argv[1], "off")) || (0 == strcmp(argv[1], "0")))
        {
            pstAoDevInfo->bMuteEnable = FALSE;
        }
        else
        {
            handle.OnPrintOut(handle, "Illegal command format.\n");
            handle.OnPrintOut(handle, "set_ao_mute [ON/on/1, OFF/off/0].\n");
            s32Ret = MI_AO_ERR_NOT_SUPPORT;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "set_ao_mute [ON/on/1, OFF/off/0].\n");
        s32Ret = MI_AO_ERR_NOT_SUPPORT;
    }

    return s32Ret;
}

static MI_S32 _MI_AO_ProcSetAoVolume(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret                  = MI_SUCCESS;
    _MI_AO_DevInfo_t *pstAoDevInfo = (_MI_AO_DevInfo_t *)pUsrData;
    MI_S32 s32VolumeDb;
    MI_U8 u8ChnIdx;

    MI_SYS_BUG_ON(806, handle.OnPrintOut == NULL);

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

        s32Ret = MHAL_AUDIO_SetGainOut(pstAoDevInfo->AoDevId, s32VolumeDb, u8ChnIdx);
        if (MI_SUCCESS == s32Ret)
        {
            pstAoDevInfo->s32VolumeDb[u8ChnIdx] = s32VolumeDb;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Illegal command format.\n");
        handle.OnPrintOut(handle, "set_ao_volume [ChnID] [-60 ~ +30dB].\n");
        s32Ret = MI_AO_ERR_NOT_SUPPORT;
    }

    return s32Ret;
}

static MI_S32 _MI_AO_ProcSetAoSrcVolume(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret                  = MI_SUCCESS;
    _MI_AO_DevInfo_t *pstAoDevInfo = (_MI_AO_DevInfo_t *)pUsrData;
    MI_S32 s32VolumeDb;
    MI_U8 u8ChnIdx;

    MI_SYS_BUG_ON(858, handle.OnPrintOut == NULL);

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
    }
    else
    {
        handle.OnPrintOut(handle, "Illegal command format.\n");
        handle.OnPrintOut(handle, "set_ao_src_volume [ChnID] [-60 ~ +30dB].\n");
        s32Ret = MI_AO_ERR_NOT_SUPPORT;
    }

    return s32Ret;
}

static MI_S32 _MI_AO_WriteFilePcm(_MI_AO_DumpPcmInfo_t *pstDumpInfo, MI_S8 *ps8Buff, MI_U32 u32Len)
{
    mm_segment_t old_fs;
    struct file *pstWriteFile = pstDumpInfo->pstFile;

    MI_SYS_BUG_ON(994, NULL == pstWriteFile);
    old_fs = get_fs();
    set_fs(KERNEL_DS);
    vfs_write(pstWriteFile, ps8Buff, u32Len, &pstWriteFile->f_pos);
    set_fs(old_fs);

    pstDumpInfo->u32TotalSize += u32Len;
    pstDumpInfo->u32FrameIndex++;
    printk("Frame count:%d, Size: %d, TotalSize:%d\n", pstDumpInfo->u32FrameIndex, u32Len, pstDumpInfo->u32TotalSize);

    if (pstDumpInfo->u32FrameIndex >= pstDumpInfo->u32FrameCount)
    {
        pstDumpInfo->bDumpEnable   = FALSE;
        pstDumpInfo->u32FrameIndex = 0;
        pstDumpInfo->u32TotalSize  = 0;
        filp_close(pstDumpInfo->pstFile, NULL);
    }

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

    MI_SYS_BUG_ON(1031, handle.OnPrintOut == NULL);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        handle.OnPrintOut(handle, "MI_AO Dev%d is disable. \n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE == _gastAoDumpPcmInfo[AoDevId].bDumpEnable)
    {
        handle.OnPrintOut(handle, "MI_AO Dev%d is dumping. \n", AoDevId);
        return MI_SUCCESS;
    }

    if (1 == pstAoDevInfo->stDevAttr.u32ChnCnt)
    {
        strcpy(au8SoundMode, "MONO");
    }
    else if (2 == pstAoDevInfo->stDevAttr.u32ChnCnt)
    {
        strcpy(au8SoundMode, "STERO");
    }

    if (3 != argc)
    {
        handle.OnPrintOut(handle, "Illegal command format.\n");
        handle.OnPrintOut(handle, "dump [Path] [Count].\n");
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

    kstrtou32(argv[2], 0, &_gastAoDumpPcmInfo[AoDevId].u32FrameCount);
    handle.OnPrintOut(handle, "Frame count:%d\n", _gastAoDumpPcmInfo[AoDevId].u32FrameCount);
    handle.OnPrintOut(handle, "Path:%s\n", au8Path);

    _gastAoDumpPcmInfo[AoDevId].pstFile = filp_open(au8Path, O_RDWR | O_CREAT, 0644);
    if (IS_ERR(_gastAoDumpPcmInfo[AoDevId].pstFile))
    {
        handle.OnPrintOut(handle, "Open Failed:%s\n", au8Path);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    _gastAoDumpPcmInfo[AoDevId].bDumpEnable = TRUE;

    return s32Ret;
}

static MI_S32 _MI_AO_CreateDevice(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    mi_sys_ModuleDevInfo_t stModInfo;
    MI_SYS_DRV_HANDLE hDevSysHandle = NULL;
    mi_sys_ModuleDevProcfsOps_t pstModuleProcfsOps;

    MI_AO_CHECK_DEVID(1104, AoDevId);

    memset(&stModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    stModInfo.eModuleId           = E_MI_MODULE_ID_AO;
    stModInfo.u32DevId            = AoDevId;
    stModInfo.u32DevInputPortNum  = 0;
    stModInfo.u32DevOutputPortNum = 0;
    stModInfo.u32DevChnNum        = 0;
    stModInfo.u32DevPassNum       = 1;
    stModInfo.astDevPassOps[0].OnBindInputPort   = NULL;
    stModInfo.astDevPassOps[0].OnUnBindInputPort = NULL;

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
        DBG_ERR(1142, "MI AO device %d fail to register dev.\n", AoDevId);
        return MI_AO_ERR_BUSY;
    }
    _gastAoDevInfo[AoDevId].hDevSysHandle = hDevSysHandle;

    mi_sys_RegistCommand("set_ao_mute", 1, _MI_AO_ProcSetAoMute, hDevSysHandle);
    mi_sys_RegistCommand("set_ao_volume", 2, _MI_AO_ProcSetAoVolume, hDevSysHandle);
    mi_sys_RegistCommand("set_ao_src_volume", 2, _MI_AO_ProcSetAoSrcVolume, hDevSysHandle);
    mi_sys_RegistCommand("dump", 2, _MI_AO_ProcDumpPcm, hDevSysHandle);

    return s32Ret;
}

static MI_S32 _MI_AO_DestroyDevice(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(1153, AoDevId);

    s32Ret = mi_sys_UnRegisterDev(_gastAoDevInfo[AoDevId].hDevSysHandle);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1179, "MI AO device %d fail to unregister dev.\n", AoDevId);
    }

    return s32Ret;
}

MI_S32 MI_AO_IMPL_UpdateQueueStatus(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, _MI_AO_IMPL_QueueInfo_t *pstQueueInfo)
{
    MI_AO_CHECK_DEVID(1190, AoDevId);
    MI_AO_CHECK_CHNID(1191, AoChn);
    memcpy(&_gastAoDevInfo[AoDevId].astChanInfo[AoChn].stUsrQueueInfo, pstQueueInfo, sizeof(_MI_AO_IMPL_QueueInfo_t));
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_InitData(_MI_AO_DevInfo_t *pstData, MI_AUDIO_DEV AoDevId)
{
    memset(pstData, 0, sizeof(*pstData));
    pstData->AoDevId = AoDevId;
    return MI_SUCCESS;
}

MI_S32 _MI_AO_Init(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AUDIO_DEV AoDevId;
    MI_S32 s32ChnIdx;

    for (AoDevId = 0; AoDevId < MI_AO_MAX_DEV_NUM; AoDevId++)
    {
        _MI_AO_IMPL_InitData(&_gastAoDevInfo[AoDevId], AoDevId);
    }

    s32Ret = MHAL_AUDIO_Init(NULL);
    if (MI_SUCCESS == s32Ret)
    {
        DBG_INFO(1220, "MI_AO init success. \n");
    }
    else
    {
        DBG_INFO(1224, "MI_AO init fail. \n");
        return s32Ret;
    }

    memset(_gastAoTimerInfo, 0, sizeof(_gastAoTimerInfo));
    memset(_gastAoDumpPcmInfo, 0, sizeof(_gastAoDumpPcmInfo));

    for (s32ChnIdx = 0; s32ChnIdx < MI_AO_MAX_CHN_NUM; s32ChnIdx++)
    {
        s32Ret = MHAL_AUDIO_SetGainOut(0, 0, s32ChnIdx);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1244, "Failed to init Ao Gain.\n");
            return s32Ret;
        }
    }
    CamOsPrintf("[%s:%d] Init Ao Gain.\n", __FUNCTION__, 1248);

    return s32Ret;
}

MI_S32 _MI_AO_DeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_AUDIO_DEV AoDevId;
    MI_S32 s32ChanlIdx;

    for (AoDevId = 0; AoDevId < MI_AO_MAX_DEV_NUM; AoDevId++)
    {
        for (s32ChanlIdx = 0; s32ChanlIdx < MI_AO_MAX_CHN_NUM; s32ChanlIdx++)
        {
            if (TRUE == _gastAoDevInfo[AoDevId].astChanInfo[s32ChanlIdx].bChanEnable)
            {
                s32Ret = MI_AO_IMPL_DisableChn(AoDevId, s32ChanlIdx);
                if (MI_SUCCESS != s32Ret)
                {
                    DBG_ERR(1269, "Dev%d Chn%d MI_AO_IMPL_DisableChn failed.\n", AoDevId, s32ChanlIdx);
                }
            }
        }

        if (TRUE == _gastAoDevInfo[AoDevId].bDevEnable)
        {
            s32Ret = MI_AO_IMPL_Disable(AoDevId);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_WRN(1279, "Dev%d MI_AO_IMPL_Disable failed\n", AoDevId);
            }
        }
    }

    s32Ret = MHAL_AUDIO_DeInit();
    if (MI_SUCCESS == s32Ret)
    {
        DBG_INFO(1287, "MI_AO Deinit success. \n");
    }
    else
    {
        DBG_ERR(1291, "MI_AO Deinit fail. \n");
    }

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

    MI_AO_CHECK_BITWIDTH(1308, _gastAoDevInfo[AoDevId].stDevAttr.eBitwidth);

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
            DBG_ERR(1370, "This chip does not support this sample rate[%d]!!!\n", _gastAoDevInfo[AoDevId].stDevAttr.eSamplerate);
            return MI_AO_ERR_ILLEGAL_PARAM;
    }

    u32ChnCnt = _gastAoDevInfo[AoDevId].stDevAttr.u32ChnCnt;
    _gastAoDevInfo[AoDevId].bInterleaved = TRUE;

    memset(&stDmaConfig, 0, sizeof(stDmaConfig));
    stDmaConfig.eWidth        = (MHAL_AUDIO_BitWidth_e)_gastAoDevInfo[AoDevId].stDevAttr.eBitwidth;
    stDmaConfig.eRate         = eMhalSampleRate;
    stDmaConfig.u16Channels   = u32ChnCnt;
    stDmaConfig.bInterleaved  = _gastAoDevInfo[AoDevId].bInterleaved;
    stDmaConfig.u32PeriodSize = _gastAoDevInfo[AoDevId].stDevAttr.u32PtNumPerFrm * stDmaConfig.u16Channels * 2;
    stDmaConfig.phyDmaAddr    = _gastAoDevInfo[AoDevId].u64DMAPhyBufAddr;
    stDmaConfig.u32BufferSize = _gastAoDevInfo[AoDevId].u32DmaBufferSize;
    stDmaConfig.u32StartThres = _gastAoDevInfo[AoDevId].stDevAttr.u32PtNumPerFrm * u32ChnCnt * 2;
    stDmaConfig.pu8DmaArea    = _gastAoDevInfo[AoDevId].pVirDMABufAddr;

    s32Ret = MHAL_AUDIO_ConfigPcmOut(AoutDevId, &stDmaConfig);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1394, "Dev%d fail to call MHAL_AUDIO_ConfigPcmOut.\n", AoDevId);
        return s32Ret;
    }
    else
    {
        DBG_INFO(1399, "Dev%d MHAL_AUDIO_ConfigPcmIn success!!!\n", AoDevId);
    }

    if (1 == AoDevId)
    {
        memset(&stI2sConfig, 0, sizeof(stI2sConfig));
        stI2sConfig.eMode  = (MHAL_AUDIO_I2sMode_e)_gastAoDevInfo[AoDevId].stDevAttr.eWorkmode;
        stI2sConfig.eWidth = (MHAL_AUDIO_BitWidth_e)_gastAoDevInfo[AoDevId].stDevAttr.eBitwidth;
        stI2sConfig.eFmt   = (MHAL_AUDIO_I2sFmt_e)_gastAoDevInfo[AoDevId].stDevAttr.WorkModeSetting.stI2sConfig.eFmt;
        stI2sConfig.eRate  = eMhalSampleRate;
        stI2sConfig.eMck   = (MHAL_AUDIO_I2sMck_e)_gastAoDevInfo[AoDevId].stDevAttr.WorkModeSetting.stI2sConfig.eMclk;
        if (TRUE == _gastAoDevInfo[AoDevId].stDevAttr.WorkModeSetting.stI2sConfig.bSyncClock)
        {
            stI2sConfig.e4WireMode = E_MHAL_AUDIO_4WIRE_ON;
        }
        else
        {
            stI2sConfig.e4WireMode = E_MHAL_AUDIO_4WIRE_OFF;
        }
        if (u32ChnCnt < 2)
        {
            stI2sConfig.u16Channels = 2;
        }
        else
        {
            stI2sConfig.u16Channels = u32ChnCnt;
        }
        if ((E_MI_AUDIO_MODE_TDM_MASTER == _gastAoDevInfo[AoDevId].stDevAttr.eWorkmode) || (E_MI_AUDIO_MODE_TDM_SLAVE == _gastAoDevInfo[AoDevId].stDevAttr.eWorkmode))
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
            DBG_ERR(1464, "Dev%d fail to call MHAL_AUDIO_ConfigI2sIn.\n", AoDevId);
            return s32Ret;
        }
        else
        {
            DBG_INFO(1469, "Dev%d MHAL_AUDIO_ConfigI2sIn success!!!\n", AoDevId);
        }
    }

    s32Ret = MHAL_AUDIO_OpenPcmOut(AoutDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1476, "Dev%d fail to call MHAL_AUDIO_OpenPcmIn.\n", AoDevId);
        return s32Ret;
    }
    else
    {
        DBG_INFO(1481, "Dev%d MHAL_AUDIO_OpenPcmIn success!!!\n", AoDevId);
    }

    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_DeinitMhal(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_AUDIO_DEV AoutDevId;

    MI_AO_CHECK_DEVID(1492, AoDevId);

    AoutDevId = AoDevId;

    s32Ret = MHAL_AUDIO_StopPcmOut(AoutDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1498, "Dev%d fail to call MHAL_AUDIO_StopPcmOut.\n", AoDevId);
        return s32Ret;
    }

    s32Ret = MHAL_AUDIO_ClosePcmOut(AoutDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(1505, "Dev%d fail to call MHAL_AUDIO_ClosePcmOut.\n", AoDevId);
        return s32Ret;
    }

    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_AllocDmaBuffer(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32BitWidthByte;
    MI_U32 u32BlkSize;
    MI_U8 u8PrivatePoolName[64];
    const MI_SYSCFG_MmapInfo_t *pstMmapInfo = NULL;

    MI_AO_TRANS_BITWIDTH_TO_BYTE(1525, _gastAoDevInfo[AoDevId].stDevAttr.eBitwidth, u32BitWidthByte);

    if ((0 != DmaBufferSize) && (0 == DmaBufferSize % 2048))
    {
        DBG_INFO(1529, "Use dma buffer size from customer!!!\n");
        DBG_INFO(1530, "Dma Buffer Size:%u\n", DmaBufferSize);
        u32BlkSize = DmaBufferSize;
    }
    else
    {
        DBG_INFO(1535, "Use dma buffer size from SDK setting!!!\n");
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
        DBG_INFO(1558, "AO Addr =  0x%x \n", pstMmapInfo->u32Addr);
        DBG_INFO(1559, "AO size =  0x%x \n", pstMmapInfo->u32Size);
        _gastAoDevInfo[AoDevId].u64DMAPhyBufAddr = pstMmapInfo->u32Addr;
    }
    else
    {
        memset(u8PrivatePoolName, 0, sizeof(u8PrivatePoolName));
        snprintf(u8PrivatePoolName, sizeof(u8PrivatePoolName) - 1, "ao-Dev%d-dma", AoDevId);
        s32Ret = mi_sys_PrivateDevChnHeapAlloc(E_MI_MODULE_ID_AO, AoDevId, 0, u8PrivatePoolName, u32BlkSize,
                                               &_gastAoDevInfo[AoDevId].u64DMAPhyBufAddr, FALSE);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1577, "Dev%d fail to alloc sys private device channel heap!!!\n", AoDevId);
            return s32Ret;
        }
    }

    _gastAoDevInfo[AoDevId].pVirDMABufAddr = mi_sys_Vmap(_gastAoDevInfo[AoDevId].u64DMAPhyBufAddr, u32BlkSize, FALSE);
    if (NULL == _gastAoDevInfo[AoDevId].pVirDMABufAddr)
    {
        DBG_ERR(1585, "Dev%d fail to vmap alloc buffer!!!\n", AoDevId);
        goto FREE_MMA_BUF;
    }

    memset(_gastAoDevInfo[AoDevId].pVirDMABufAddr, 0, u32BlkSize);
    return s32Ret;

FREE_MMA_BUF:
    if ((NULL != pstMmapInfo) && (_gastAoDevInfo[AoDevId].u32DmaBufferSize <= pstMmapInfo->u32Size))
    {
        DBG_INFO(1595, "AO Free buffer =  0x%x \n", pstMmapInfo->u32Addr);
    }
    else
    {
        s32Ret = mi_sys_PrivateDevChnHeapFree(E_MI_MODULE_ID_AO, AoDevId, 0, _gastAoDevInfo[AoDevId].u64DMAPhyBufAddr);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1602, "Dev%d fail to free sys private device channel heap!!!", AoDevId);
        }
    }

    return MI_AO_ERR_BUSY;
}

static MI_S32 _MI_AO_IMPL_FreeDmaBuffer(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret                           = MI_SUCCESS;
    const MI_SYSCFG_MmapInfo_t *pstMmapInfo = NULL;

    MI_AO_CHECK_DEVID(1619, AoDevId);

    mi_sys_UnVmap(_gastAoDevInfo[AoDevId].pVirDMABufAddr);
    MI_SYSCFG_GetMmapInfo("E_MMAP_ID_AO", &pstMmapInfo);
    if ((NULL != pstMmapInfo) && (_gastAoDevInfo[AoDevId].u32DmaBufferSize <= pstMmapInfo->u32Size))
    {
        DBG_INFO(1625, "AO Free buffer =  0x%x \n", pstMmapInfo->u32Addr);
    }
    else
    {
        s32Ret = mi_sys_PrivateDevChnHeapFree(E_MI_MODULE_ID_AO, AoDevId, 0, _gastAoDevInfo[AoDevId].u64DMAPhyBufAddr);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1632, "Dev%d fail to free sys private device channel heap!!!", AoDevId);
        }
    }

    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_AllocTmpBuffer(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32BitWidthByte;
    MI_U32 u32BlkSize;
    MI_U8 u8PrivatePoolName[64];
    const MI_SYSCFG_MmapInfo_t *pstMmapInfo = NULL;

    MI_AO_TRANS_BITWIDTH_TO_BYTE(1648, _gastAoDevInfo[AoDevId].stDevAttr.eBitwidth, u32BitWidthByte);

    if ((0 != DmaBufferSize) && (0 == DmaBufferSize % 2048))
    {
        DBG_INFO(1652, "Use dma buffer size from customer!!!\n");
        DBG_INFO(1653, "Dma Buffer Size:%u\n", DmaBufferSize);
        u32BlkSize = DmaBufferSize;
    }
    else
    {
        DBG_INFO(1658, "Use dma buffer size from SDK setting!!!\n");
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
        DBG_INFO(1680, "AO Addr =  0x%x \n", pstMmapInfo->u32Addr);
        DBG_INFO(1681, "AO size =  0x%x \n", pstMmapInfo->u32Size);
        _gastAoDevInfo[AoDevId].u64TmpPhyBufAddr = pstMmapInfo->u32Addr;
    }
    else
    {
        memset(u8PrivatePoolName, 0, sizeof(u8PrivatePoolName));
        snprintf(u8PrivatePoolName, sizeof(u8PrivatePoolName) - 1, "ao-Dev%d-tmp", AoDevId);
        s32Ret = mi_sys_PrivateDevChnHeapAlloc(E_MI_MODULE_ID_AO, AoDevId, 0, u8PrivatePoolName, u32BlkSize,
                                               &_gastAoDevInfo[AoDevId].u64TmpPhyBufAddr, FALSE);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1699, "Dev%d fail to alloc sys private device channel heap!!!\n", AoDevId);
            return s32Ret;
        }
    }

    _gastAoDevInfo[AoDevId].pVirTmpBufAddr = mi_sys_Vmap(_gastAoDevInfo[AoDevId].u64TmpPhyBufAddr, u32BlkSize, FALSE);
    if (NULL == _gastAoDevInfo[AoDevId].pVirTmpBufAddr)
    {
        DBG_ERR(1707, "Dev%d fail to vmap alloc buffer!!!\n", AoDevId);
        goto FREE_MMA_BUF;
    }

    memset(_gastAoDevInfo[AoDevId].pVirTmpBufAddr, 0, u32BlkSize);
    return s32Ret;

FREE_MMA_BUF:
    if ((NULL != pstMmapInfo) && (_gastAoDevInfo[AoDevId].u32TmpBufferSize <= pstMmapInfo->u32Size))
    {
        DBG_INFO(1717, "AO Free tmp buffer =  0x%x \n", pstMmapInfo->u32Addr);
    }
    else
    {
        s32Ret = mi_sys_PrivateDevChnHeapFree(E_MI_MODULE_ID_AO, AoDevId, 0, _gastAoDevInfo[AoDevId].u64TmpPhyBufAddr);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1724, "Dev%d fail to free sys private device channel heap!!!", AoDevId);
        }
    }

    return MI_AO_ERR_BUSY;
}

static MI_S32 _MI_AO_IMPL_FreeTmpBuffer(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret                           = MI_SUCCESS;
    const MI_SYSCFG_MmapInfo_t *pstMmapInfo = NULL;

    MI_AO_CHECK_DEVID(1741, AoDevId);

    mi_sys_UnVmap(_gastAoDevInfo[AoDevId].pVirTmpBufAddr);
    MI_SYSCFG_GetMmapInfo("E_MMAP_ID_AO_TMP", &pstMmapInfo);
    if ((NULL != pstMmapInfo) && (_gastAoDevInfo[AoDevId].u32TmpBufferSize <= pstMmapInfo->u32Size))
    {
        DBG_INFO(1747, "AO Free tmp buffer =  0x%x \n", pstMmapInfo->u32Addr);
    }
    else
    {
        s32Ret = mi_sys_PrivateDevChnHeapFree(E_MI_MODULE_ID_AO, AoDevId, 0, _gastAoDevInfo[AoDevId].u64TmpPhyBufAddr);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(1754, "Dev%d fail to free sys private device channel heap!!!");
        }
    }

    return s32Ret;
}

MI_BOOL _MI_AO_CheckChannelCount(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_U8 u8LineOutSupportChnCnt[]     = {1, 2};
    MI_U8 u8NormalI2sRxSupportChnCnt[] = {1, 2};
    MI_U8 u8TdmI2sRxSupportChnCnt[]    = {1, 2};
    MI_BOOL bFound                     = FALSE;
    MI_U8 *u8pChnCnt                   = NULL;
    MI_U8 u8ArraySize                  = 0;
    MI_U8 i                            = 0;

    if (0 == pstAttr->u32ChnCnt)
    {
        return FALSE;
    }

    if (0 == AoDevId)
    {
        u8pChnCnt   = u8LineOutSupportChnCnt;
        u8ArraySize = sizeof(u8LineOutSupportChnCnt) / sizeof(u8LineOutSupportChnCnt[0]);
    }
    else if (1 == AoDevId)
    {
        if ((E_MI_AUDIO_MODE_I2S_MASTER == pstAttr->eWorkmode) || (E_MI_AUDIO_MODE_I2S_SLAVE == pstAttr->eWorkmode))
        {
            u8pChnCnt   = u8NormalI2sRxSupportChnCnt;
            u8ArraySize = sizeof(u8NormalI2sRxSupportChnCnt) / sizeof(u8NormalI2sRxSupportChnCnt[0]);
        }
        else if ((E_MI_AUDIO_MODE_TDM_MASTER == pstAttr->eWorkmode) || (E_MI_AUDIO_MODE_TDM_SLAVE == pstAttr->eWorkmode))
        {
            u8pChnCnt   = u8TdmI2sRxSupportChnCnt;
            u8ArraySize = sizeof(u8TdmI2sRxSupportChnCnt) / sizeof(u8TdmI2sRxSupportChnCnt[0]);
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

MI_S32 MI_AO_IMPL_SetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(1853, AoDevId);
    MI_AO_CHECK_POINTER(1854, pstAttr);

    if (TRUE == _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(1859, "Dev%d has been already enbale device!!!\n", AoDevId);
        return MI_AO_ERR_NOT_PERM;
    }

    if ((E_MI_AUDIO_MODE_TDM_MASTER == pstAttr->eWorkmode) || (E_MI_AUDIO_MODE_TDM_SLAVE == pstAttr->eWorkmode))
    {
        if ((4 != pstAttr->WorkModeSetting.stI2sConfig.u32TdmSlots) && (8 != pstAttr->WorkModeSetting.stI2sConfig.u32TdmSlots))
        {
            DBG_ERR(1907, "This chip only supports 4/8 Tdm slots.\n");
            return MI_AO_ERR_ILLEGAL_PARAM;
        }
    }

    if ((E_MI_AUDIO_BIT_WIDTH_16 != pstAttr->WorkModeSetting.stI2sConfig.eI2sBitWidth)
        && (E_MI_AUDIO_BIT_WIDTH_32 != pstAttr->WorkModeSetting.stI2sConfig.eI2sBitWidth))
    {
        DBG_ERR(1915, "This chip only supports 16/32 I2s bit width.\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }

    if (FALSE == _MI_AO_CheckChannelCount(AoDevId, pstAttr))
    {
        DBG_ERR(1923, "Invalid channel count!!!\n");
        if (0 == AoDevId)
        {
            DBG_ERR(1926, "LineOut only supports 1 or 2 channel(s)!!!\n");
        }
        else if (1 == AoDevId)
        {
            if ((E_MI_AUDIO_MODE_I2S_MASTER == pstAttr->eWorkmode) || (E_MI_AUDIO_MODE_I2S_SLAVE == pstAttr->eWorkmode))
            {
                DBG_ERR(1933, "Normal I2S only supports 1 or 2 channel(s)!!!\n");
            }
            else if ((E_MI_AUDIO_MODE_TDM_MASTER == pstAttr->eWorkmode) || (E_MI_AUDIO_MODE_TDM_SLAVE == pstAttr->eWorkmode))
            {
                DBG_ERR(1939, "Tdm I2S only supports 1 or 2 channel(s)!!!\n");
            }
        }
        return MI_AO_ERR_ILLEGAL_PARAM;
    }

    memcpy(&_gastAoDevInfo[AoDevId].stDevAttr, pstAttr, sizeof(MI_AUDIO_Attr_t));
    _gastAoDevInfo[AoDevId].AoDevId     = AoDevId;
    _gastAoDevInfo[AoDevId].bDevAttrSet = TRUE;

    return s32Ret;
}

MI_S32 MI_AO_IMPL_GetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(1977, AoDevId);
    MI_AO_CHECK_POINTER(1978, pstAttr);

    memcpy(pstAttr, &_gastAoDevInfo[AoDevId].stDevAttr, sizeof(MI_AUDIO_Attr_t));

    return s32Ret;
}

MI_S32 MI_AO_IMPL_Enable(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    CamOsTimespec_t stTime;

    MI_AO_CHECK_DEVID(2000, AoDevId);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevAttrSet)
    {
        DBG_ERR(2005, "Dev%d has not be set pub attribute.\n", AoDevId);
        return MI_AO_ERR_NOT_CONFIG;
    }

    if (TRUE == _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(2011, "Dev%d has been enabled.\n", AoDevId);
        return MI_SUCCESS;
    }

    s32Ret = _MI_AO_IMPL_AllocTmpBuffer(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2019, "Dev%d alloc tmp buffer error!!!\n", AoDevId);
        return s32Ret;
    }

    s32Ret = _MI_AO_IMPL_AllocDmaBuffer(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2026, "Dev%d alloc dma buffer error!!!\n", AoDevId);
        goto FREE_TMP_BUF;
    }

    s32Ret = _MI_AO_IMPL_InitMhal(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2033, "Dev%d init mhal error!!!\n", AoDevId);
        goto FREE_DMA_BUF;
    }

    s32Ret = _MI_AO_CreateDevice(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2040, "Dev%d create device error!!!\n", AoDevId);
        goto DEINIT_MHAL;
    }

    CamOsGetMonotonicTime(&stTime);
    _gastAoDevInfo[AoDevId].u64StartTime = stTime.nSec;
    _gastAoDevInfo[AoDevId].bDevEnable   = TRUE;
    DBG_INFO(2047, "MI_AO IMPL Enable success. \n");

    return s32Ret;

DEINIT_MHAL:
    s32Ret = _MI_AO_IMPL_DeinitMhal(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2055, "Dev%d failed to deinit mhal!!!\n");
    }

FREE_DMA_BUF:
    s32Ret = _MI_AO_IMPL_FreeDmaBuffer(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2062, "Dev%d failed to free dma buffer!!!\n");
    }

FREE_TMP_BUF:
    s32Ret = _MI_AO_IMPL_FreeTmpBuffer(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2069, "Dev%d failed to free tmp buffer!!!\n");
    }
    else
    {
        s32Ret = MI_AO_ERR_BUSY;
    }

    return s32Ret;
}

MI_S32 MI_AO_IMPL_Disable(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnIdx;

    MI_AO_CHECK_DEVID(2093, AoDevId);

    if (FALSE == _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(2097, "Dev%d has been disabled.\n", AoDevId);
        return MI_SUCCESS;
    }

    for (u32ChnIdx = 0; u32ChnIdx < MI_AO_MAX_CHN_NUM; u32ChnIdx++)
    {
        if (TRUE == _gastAoDevInfo[AoDevId].astChanInfo[u32ChnIdx].bChanEnable)
        {
            DBG_ERR(2105, "Dev%d Chn%d is enable.\n", AoDevId, u32ChnIdx);
            return MI_AO_ERR_BUSY;
        }
    }

    s32Ret = _MI_AO_IMPL_DeinitMhal(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2113, "Dev%d deinit mhal error!!!\n", AoDevId);
    }

    s32Ret = _MI_AO_IMPL_FreeDmaBuffer(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2119, "Dev%d free dma buffer error!!!\n", AoDevId);
    }

    s32Ret = _MI_AO_IMPL_FreeTmpBuffer(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2125, "Dev%d free tmp buffer error!!!\n", AoDevId);
    }

    s32Ret = _MI_AO_DestroyDevice(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2141, "Dev%d destroy device error!!!\n", AoDevId);
    }

    _gastAoDevInfo[AoDevId].u32StartWriteSize = 0;
    _gastAoDevInfo[AoDevId].u64GetTotalSize   = 0;
    _gastAoDevInfo[AoDevId].bStartPcmOut      = FALSE;
    _gastAoDevInfo[AoDevId].bDevEnable        = FALSE;
    DBG_INFO(2148, "MI_AO IMPL Disable success. \n");

    return s32Ret;
}

MI_S32 MI_AO_IMPL_EnableChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(2167, AoDevId);
    MI_AO_CHECK_CHNID(2168, AoChn);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(2172, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE == _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(2178, "Dev%d Chn%d has been enabled.\n", AoDevId, AoChn);
        return MI_SUCCESS;
    }

    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanEnable    = TRUE;
    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].s32ChnId       = AoChn;
    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bPortEnable    = TRUE;
    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].s32InputPortId = 0;
    DBG_INFO(2204, "MI_AO Enable Chn success. \n");

    return s32Ret;
}

MI_S32 MI_AO_IMPL_DisableChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(2222, AoDevId);
    MI_AO_CHECK_CHNID(2223, AoChn);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(2227, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (FALSE == _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(2233, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        return MI_SUCCESS;
    }

    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanEnable    = FALSE;
    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].s32ChnId       = AoChn;
    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bPortEnable    = FALSE;
    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].s32InputPortId = 0;
    DBG_INFO(2247, "MI_AO Disbale Chn success. \n");

    return s32Ret;
}

MI_S32 MI_AO_IMPL_PauseChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(2266, AoDevId);
    MI_AO_CHECK_CHNID(2267, AoChn);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(2271, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(2277, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE == _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanPause)
    {
        DBG_ERR(2283, "Dev%d Chn%d has been paused.\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_PERM;
    }

    s32Ret = MHAL_AUDIO_PausePcmOut(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2290, "Dev%d Chn%d failed to call MHAL_AUDIO_PausePcmOut!!!, error number:%d.\n", AoDevId, AoChn, s32Ret);
        return MI_AO_ERR_BUSY;
    }

    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanPause = TRUE;

    return s32Ret;
}

MI_S32 MI_AO_IMPL_ResumeChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(2313, AoDevId);
    MI_AO_CHECK_CHNID(2314, AoChn);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(2318, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(2324, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (FALSE == _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanPause)
    {
        DBG_ERR(2330, "Dev%d Chn%d has been resumed.\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_PERM;
    }

    s32Ret = MHAL_AUDIO_ResumePcmOut(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2338, "Dev%d Chn%d failed to call MHAL_AUDIO_ResumePcmOut!!!, error number:%d.\n", AoDevId, AoChn, s32Ret);
        return MI_AO_ERR_BUSY;
    }

    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanPause = FALSE;

    return s32Ret;
}

MI_S32 MI_AO_IMPL_ClearChnBuf(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(2360, AoDevId);
    MI_AO_CHECK_CHNID(2361, AoChn);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(2365, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(2371, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_ENABLED;
    }

    s32Ret = MHAL_AUDIO_PrepareToRestartPcmOut(AoDevId);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2378, "Dev%d Chn%d failed to call MHAL_AUDIO_PrepareToRestartPcmOut!!!, error number:%d.\n", AoDevId, AoChn, s32Ret);
        return MI_AO_ERR_BUSY;
    }

    _gastAoDevInfo[AoDevId].u32StartWriteSize = 0;
    _gastAoDevInfo[AoDevId].bStartPcmOut      = FALSE;

    return s32Ret;
}

MI_S32 MI_AO_IMPL_QueryChnStat(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnState_t *pstStatus)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(2404, AoDevId);
    MI_AO_CHECK_CHNID(2405, AoChn);
    MI_AO_CHECK_POINTER(2406, pstStatus);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(2410, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(2416, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_ENABLED;
    }

    memset(pstStatus, 0, sizeof(MI_AO_ChnState_t));
    s32Ret = MHAL_AUDIO_GetPcmOutCurrDataLen(AoDevId, &pstStatus->u32ChnBusyNum);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2424, "Dev%d Chn%d failed to call MHAL_AUDIO_GetPcmOutCurrDataLen!!!, error number:%d.\n", AoDevId, AoChn, s32Ret);
        return MI_AO_ERR_BUSY;
    }

    pstStatus->u32ChnTotalNum = _gastAoDevInfo[AoDevId].u32DmaBufferSize;
    pstStatus->u32ChnFreeNum  = pstStatus->u32ChnTotalNum - pstStatus->u32ChnBusyNum;

    return s32Ret;
}

MI_S32 MI_AO_IMPL_SetVolume(MI_AUDIO_DEV AoDevId, MI_S32 s32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8ChnIdx;

    MI_AO_CHECK_DEVID(2449, AoDevId);

    if ((s32VolumeDb < -60) || (s32VolumeDb > 30))
    {
        DBG_ERR(2453, "s32VolumeDb is out of range!!!\n Ao [-60, 30].\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(2459, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    for (u8ChnIdx = 0; u8ChnIdx < MI_AO_MAX_CHN_NUM; u8ChnIdx++)
    {
        s32Ret = MHAL_AUDIO_SetGainOut(AoDevId, s32VolumeDb, u8ChnIdx);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(2468, "Dev%d Chn%d failed to call MHAL_AUDIO_SetGainOut!!!, error number:%d.\n", AoDevId, u8ChnIdx, s32Ret);
            return MI_AO_ERR_BUSY;
        }
        _gastAoDevInfo[AoDevId].s32VolumeDb[u8ChnIdx] = s32VolumeDb;
    }

    return s32Ret;
}

MI_S32 MI_AO_IMPL_GetVolume(MI_AUDIO_DEV AoDevId, MI_S32 *ps32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(2491, AoDevId);
    MI_AO_CHECK_POINTER(2492, ps32VolumeDb);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(2496, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    *ps32VolumeDb = _gastAoDevInfo[AoDevId].s32VolumeDb[0];

    return s32Ret;
}

MI_S32 MI_AO_IMPL_SetMute(MI_AUDIO_DEV AoDevId, MI_BOOL bEnable)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(2518, AoDevId);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(2522, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    _gastAoDevInfo[AoDevId].bMuteEnable = bEnable;

    return s32Ret;
}

MI_S32 MI_AO_IMPL_GetMute(MI_AUDIO_DEV AoDevId, MI_BOOL *pbEnable)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(2545, AoDevId);
    MI_AO_CHECK_POINTER(2546, pbEnable);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(2550, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    *pbEnable = _gastAoDevInfo[AoDevId].bMuteEnable;

    return s32Ret;
}

MI_S32 MI_AO_IMPL_ClrPubAttr(MI_AUDIO_DEV AoDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(2571, AoDevId);

    if (FALSE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(2575, "Dev%d has been enable!!!\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    _gastAoDevInfo[AoDevId].bDevAttrSet = FALSE;
    memset(&_gastAoDevInfo[AoDevId].stDevAttr, 0, sizeof(MI_AUDIO_Attr_t));

    return s32Ret;
}

MI_S32 MI_AO_IMPL_SendFrame(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_Frame_t *pstData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    void *pvTmpBuff;
    MHAL_AUDIO_DEV AoutDevId       = AoDevId;
    _MI_AO_DevInfo_t *pstAoDevInfo = &_gastAoDevInfo[AoDevId];
    MI_U32 u32DmaBusySize, u32DmaFreeSize;
    MI_S32 s32WriteActualSize;
    MI_U32 u32BitWidthByte;
    MI_U32 u32AoStartThreshold;
    MI_U32 *pu32WriteTotalFrmCnt = &pstAoDevInfo->u32WriteTotalFrmCnt;
    MI_U32 *pu32StartWriteSize   = &pstAoDevInfo->u32StartWriteSize;
    MI_U64 *pu64GetTotalSize     = &pstAoDevInfo->u64GetTotalSize;
    MI_BOOL bXrun;
    MI_U32 u32ChnCnt;

    MI_AO_CHECK_DEVID(2606, AoDevId);
    u32ChnCnt = pstAoDevInfo->stDevAttr.u32ChnCnt;
    pvTmpBuff = pstAoDevInfo->pVirTmpBufAddr;
    MI_AO_TRANS_BITWIDTH_TO_BYTE(2601, pstAoDevInfo->stDevAttr.eBitwidth, u32BitWidthByte);
    u32AoStartThreshold = pstAoDevInfo->stDevAttr.u32PtNumPerFrm * u32BitWidthByte * u32ChnCnt;

    MI_AO_CHECK_CHNID(2607, AoChn);
    MI_AO_CHECK_POINTER(2608, pstData);

    if (FALSE == _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(2612, "Dev%d has not been enable!!!\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (FALSE == _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(2618, "Dev%d Chn%d has not been enable!!!\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (NULL == pvTmpBuff)
    {
        DBG_ERR(2624, "NULL Pointer\n");
        return MI_AO_ERR_NULL_PTR;
    }

    if (pstData->u32Len > pstAoDevInfo->u32TmpBufferSize)
    {
        DBG_ERR(2630, "%u bytes do not fit in the buffer of %u\n", pstData->u32Len, pstAoDevInfo->u32TmpBufferSize);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }

    if ((MI_U32)pstData->apVirAddr[0] >= PAGE_OFFSET)
    {
        CamOsMemInvalidate(pstData->apVirAddr[0], pstData->u32Len);
        memcpy(pvTmpBuff, pstData->apVirAddr[0], pstData->u32Len);
    }
    else
    {
        if (CamOsCopyFromUpperLayer(pvTmpBuff, pstData->apVirAddr[0], pstData->u32Len))
            return MI_AO_ERR_ILLEGAL_PARAM;
    }

    MI_AO_CHECK_XRUN(2650, AoutDevId);

    if (TRUE == pstAoDevInfo->bMuteEnable)
    {
        memset(pvTmpBuff, 0, pstData->u32Len);
    }

    MI_AO_CHECK_XRUN(2663, AoutDevId);

    s32Ret = MHAL_AUDIO_GetPcmOutCurrDataLen(AoutDevId, &u32DmaBusySize);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR(2677, "Dev%d Chn%d failed to call MHAL_AUDIO_GetPcmOutCurrDataLen!!!, error number:%d.\n", AoDevId, AoChn, s32Ret);
        return MI_AO_ERR_BUSY;
    }

    u32DmaFreeSize = pstAoDevInfo->u32DmaBufferSize - u32DmaBusySize;
    if (u32DmaFreeSize < pstData->u32Len)
    {
        DBG_ERR(2684, "DMA has not enough free size!!!, Dma free size[%u], Data size[%u]\n", u32DmaFreeSize, pstData->u32Len);
        return MI_AO_ERR_NOBUF;
    }

    MI_AO_CHECK_XRUN(2691, AoutDevId);

    while (1)
    {
        s32WriteActualSize = MHAL_AUDIO_WriteDataOut(AoutDevId, pvTmpBuff, pstData->u32Len, TRUE);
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
                        DBG_ERR(2721, "Try to start pcm out again!!!\n");
                        pstAoDevInfo->bStartPcmOut = FALSE;
                    }
                    pstAoDevInfo->bStartPcmOut = TRUE;
                    CamOsPrintf("[%s:%d] Strat pcm out success!!!\n", __func__, 2716);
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
            DBG_ERR(2753, "Dma buffer is full!!!\n");
            return MI_AO_ERR_NOBUF;
        }
        else
        {
            MI_AO_CHECK_XRUN(2761, AoutDevId);
        }
    }

    return s32Ret;
}

MI_S32 MI_AO_IMPL_GetAoStartPts(MI_AUDIO_DEV AoDevId, MI_U64 *pu64StartPts)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(2776, AoDevId);
    MI_AO_CHECK_POINTER(2777, pu64StartPts);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_ReadAoData(MI_AUDIO_DEV AoDevId, MI_U8 *pu8Buff, MI_U32 u32Count)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(2786, AoDevId);
    MI_AO_CHECK_POINTER(2787, pu8Buff);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_LseekAoData(MI_AUDIO_DEV AoDevId, MI_S64 s64Offset, MI_S32 s32Origin)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(2796, AoDevId);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_SetChnParam(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(2817, AoDevId);
    MI_AO_CHECK_CHNID(2818, AoChn);
    MI_AO_CHECK_POINTER(2819, pstChnParam);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(2823, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE == pstChnParam->stChnGain.bEnableGainSet)
    {
        s32Ret = MHAL_AUDIO_SetGainOut(AoDevId, pstChnParam->stChnGain.s16Gain, AoChn);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(2833, "Failure to set gain out!!!\n");
            return MI_AO_ERR_BUSY;
        }
        _gastAoDevInfo[AoDevId].s32VolumeDb[AoChn] = pstChnParam->stChnGain.s16Gain;
    }
    else if (FALSE == pstChnParam->stChnGain.bEnableGainSet)
    {
        return MI_SUCCESS;
    }

    _gastAoDevInfo[AoDevId].stChnParam[AoChn].stChnGain.bEnableGainSet = pstChnParam->stChnGain.bEnableGainSet;
    _gastAoDevInfo[AoDevId].stChnParam[AoChn].stChnGain.s16Gain        = pstChnParam->stChnGain.s16Gain;

    return s32Ret;
}

MI_S32 MI_AO_IMPL_GetChnParam(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(2864, AoDevId);
    MI_AO_CHECK_CHNID(2865, AoChn);
    MI_AO_CHECK_POINTER(2866, pstChnParam);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(2870, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    memcpy(pstChnParam, &_gastAoDevInfo[AoDevId].stChnParam[AoChn], sizeof(MI_AO_ChnParam_t));

    return s32Ret;
}

MI_S32 MI_AO_IMPL_SetSrcGain(MI_AUDIO_DEV AoDevId, MI_S32 s32VolumeDb)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8ChnIdx;

    MI_AO_CHECK_DEVID(2895, AoDevId);

    if ((s32VolumeDb < -60) || (s32VolumeDb > 30))
    {
        DBG_ERR(2899, "s32VolumeDb is out of range!!!\n Ao [-60, 30].\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(2905, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    for (u8ChnIdx = 0; u8ChnIdx < MI_AO_MAX_CHN_NUM; u8ChnIdx++)
    {
        s32Ret = MHAL_AUDIO_SetSrcGain(AoDevId, s32VolumeDb, u8ChnIdx);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR(2914, "Dev%d Chn%d failed to call MHAL_AUDIO_SetGainOut!!!, error number:%d.\n", AoDevId, u8ChnIdx, s32Ret);
            return MI_AO_ERR_BUSY;
        }
    }

    return s32Ret;
}

MI_S32 MI_AO_IMPL_GetChipDevNum(MI_U8 *pu8ChipDevNum)
{
    MI_S32 s32Ret = MI_SUCCESS;

    *pu8ChipDevNum = MI_AO_MAX_DEV_NUM;
    return s32Ret;
}

MI_S32 MI_AO_IMPL_EnableReSmp(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_SampleRate_e eInSampleRate)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(2942, AoDevId);
    MI_AO_CHECK_CHNID(2943, AoChn);
    if ((E_MI_AUDIO_SAMPLE_RATE_8000 != eInSampleRate) && (E_MI_AUDIO_SAMPLE_RATE_16000 != eInSampleRate)
        && (E_MI_AUDIO_SAMPLE_RATE_32000 != eInSampleRate) && (E_MI_AUDIO_SAMPLE_RATE_48000 != eInSampleRate))
    {
        DBG_ERR(2944, "Sample Rate is illegal = %u.\n", eInSampleRate);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(2948, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(2954, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE == _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bResampleEnable)
    {
        DBG_ERR(2960, "Dev%d Chn%d has been enable resample!!!\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_SUPPORT;
    }

    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bResampleEnable = TRUE;
    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].eInResampleRate = eInSampleRate;

    return s32Ret;
}

MI_S32 MI_AO_IMPL_DisableReSmp(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(2976, AoDevId);
    MI_AO_CHECK_CHNID(2977, AoChn);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(2981, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(2987, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (FALSE == _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bResampleEnable)
    {
        DBG_ERR(2993, "Dev%d Chn%d has been disable resample!!!\n", AoDevId, AoChn);
        return MI_SUCCESS;
    }

    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bResampleEnable = FALSE;

    return s32Ret;
}

MI_S32 MI_AO_IMPL_SetVqeAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_VqeConfig_t *pstVqeConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(3008, AoDevId);
    MI_AO_CHECK_CHNID(3009, AoChn);
    MI_AO_CHECK_POINTER(3010, pstVqeConfig);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(3014, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(3020, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (FALSE != _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bVqeEnable)
    {
        DBG_ERR(3026, "Dev%d Chn%d has been enabled vqe.\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_PERM;
    }

    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bVqeAttrSet = TRUE;
    memcpy(&_gastAoDevInfo[AoDevId].astChanInfo[AoChn].stAoVqeConfig, pstVqeConfig, sizeof(MI_AO_VqeConfig_t));

    return s32Ret;
}

MI_S32 MI_AO_IMPL_EnableVqe(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(3043, AoDevId);
    MI_AO_CHECK_CHNID(3044, AoChn);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(3049, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(3055, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bVqeAttrSet)
    {
        DBG_ERR(3061, "Dev%d Chn%d has not been set vqe attribute.\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_PERM;
    }

    if (TRUE == _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bVqeEnable)
    {
        DBG_ERR(3067, "Dev%d Chn%d has been enabled vqe.\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_SUPPORT;
    }

    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bVqeEnable = TRUE;

    return s32Ret;
}

MI_S32 MI_AO_IMPL_DisableVqe(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(3081, AoDevId);
    MI_AO_CHECK_CHNID(3082, AoChn);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(3086, "Dev%d has not been enabled.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(3092, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bVqeAttrSet)
    {
        DBG_ERR(3098, "Dev%d Chn%d has not been set vqe attribute.\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_PERM;
    }

    if (FALSE == _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bVqeEnable)
    {
        DBG_ERR(3104, "Dev%d Chn%d has been disabled vqe.\n", AoDevId, AoChn);
        return MI_SUCCESS;
    }

    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bVqeEnable = FALSE;

    return s32Ret;
}

MI_S32 MI_AO_IMPL_SetAdecAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_AdecConfig_t *pstAdecConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(3117, AoDevId);
    MI_AO_CHECK_CHNID(3118, AoChn);
    MI_AO_CHECK_POINTER(3119, pstAdecConfig);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(3123, "Dev%d has not been set enable.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(3129, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (FALSE != _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bAdecEnable)
    {
        DBG_ERR(3135, "Dev%d Chn%d has been enabled adec.\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_PERM;
    }

    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bAdecAttrSet = TRUE;
    memcpy(&_gastAoDevInfo[AoDevId].astChanInfo[AoChn].stAoAdecConfig, pstAdecConfig, sizeof(MI_AO_AdecConfig_t));

    return s32Ret;
}

MI_S32 MI_AO_IMPL_EnableAdec(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(3149, AoDevId);
    MI_AO_CHECK_CHNID(3150, AoChn);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(3154, "Dev%d has not been enable.\n", AoDevId);
        return MI_AO_ERR_BUSY;
    }

    if (TRUE != _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(3160, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bAdecAttrSet)
    {
        DBG_ERR(3166, "Dev%d Chn%d has not been set adec attribute.\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_PERM;
    }

    if (TRUE == _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bAdecEnable)
    {
        DBG_ERR(3172, "Dev%d Chn%d has been enabled adec.\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_SUPPORT;
    }

    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bAdecEnable = TRUE;

    return s32Ret;
}

MI_S32 MI_AO_IMPL_DisableAdec(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_AO_CHECK_DEVID(3185, AoDevId);
    MI_AO_CHECK_CHNID(3186, AoChn);

    if (TRUE != _gastAoDevInfo[AoDevId].bDevEnable)
    {
        DBG_ERR(3190, "Dev%d has not been enable.\n", AoDevId);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bChanEnable)
    {
        DBG_ERR(3196, "Dev%d Chn%d has not been enabled.\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_ENABLED;
    }

    if (TRUE != _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bAdecAttrSet)
    {
        DBG_ERR(3202, "Dev%d Chn%d has not been set aenc attribute.\n", AoDevId, AoChn);
        return MI_AO_ERR_NOT_PERM;
    }

    if (FALSE == _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bAdecEnable)
    {
        DBG_ERR(3208, "Dev%d Chn%d has not been enabled aenc.\n", AoDevId, AoChn);
        return MI_SUCCESS;
    }

    _gastAoDevInfo[AoDevId].astChanInfo[AoChn].bAdecEnable = FALSE;

    return s32Ret;
}
