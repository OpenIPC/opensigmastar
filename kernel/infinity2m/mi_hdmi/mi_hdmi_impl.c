#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/string.h>

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_print.h"
#include "mi_sys_debug.h"
#include "mi_hdmi_datatype.h"
#include "mhal_hdmitx_datatype.h"
#include "mhal_hdmitx.h"
#include "mi_hdmi_impl.h"

#define MI_HDMI_VERSION 0x210
#define MI_HDMI_EDID_BLOCK_SIZE 128
#define MI_HDMI_EDID_EXT_COUNT 126

/* values that no MhalHdmitx enum has: the driver takes its default for them */
#define MI_HDMI_WRONG_COLOR 0x1e1
#define MI_HDMI_WRONG_DEPTH 0x1e2
#define MI_HDMI_WRONG_MODE 0x1e3

#define CHECK_INIT(line)                                       \
    do                                                         \
    {                                                          \
        if (!_gstHdmiModule.bInited)                           \
        {                                                      \
            DBG_WRN(line, "Module is %s\n", "NOT Inited!");    \
            return MI_ERR_HDMI_NOT_INIT;                       \
        }                                                      \
    } while (0)

#define CHECK_DEVID(line, eHdmi)                               \
    do                                                         \
    {                                                          \
        if (eHdmi >= E_MI_HDMI_ID_MAX)                         \
        {                                                      \
            DBG_ERR(line, "Invalid DevId: %d\n", eHdmi);       \
            return MI_ERR_HDMI_INVALID_DEVID;                  \
        }                                                      \
    } while (0)

#define CHECK_PTR(line, ptr)                                   \
    do                                                         \
    {                                                          \
        if (!ptr)                                              \
        {                                                      \
            DBG_ERR(line, "MI_ERR_INVALID_PARAMETER!\n");      \
            return E_MI_ERR_ILLEGAL_PARAM;                     \
        }                                                      \
    } while (0)

#define CHECK_OPEN(line, pstDev)                               \
    do                                                         \
    {                                                          \
        if (!pstDev->bOpened)                                  \
        {                                                      \
            DBG_WRN(line, "Module is NOT opened!\n");          \
            return MI_ERR_HDMI_NOT_INIT;                       \
        }                                                      \
    } while (0)

typedef struct
{
    void *pHalCtx;
    MI_SYS_DRV_HANDLE hDevSysHandle;
    MI_U32 u32DevId;
    MI_BOOL bOpened;
    MI_BOOL bPowerOn;
    MI_BOOL bAvMute;
    MI_BOOL bAvOn;
    MI_BOOL bSignalOn;
    MI_HDMI_Attr_t stAttr;
    MI_HDMI_ColorType_e eInColor;
    MI_HDMI_AviInfoFrameVer_t stAviInfoFrame;
    MI_HDMI_AudInfoFrameVer_t stAudInfoFrame;
    MI_HDMI_SpdInfoFrame_t stSpdInfoFrame;
} MI_HDMI_Dev_t;

extern struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);

static struct
{
    MI_BOOL bInited;
    MI_U32 u32Version;
    MI_HDMI_Dev_t astDev[E_MI_HDMI_ID_MAX];
} _gstHdmiModule;

static const char *_MI_HDMI_ColorName(MI_HDMI_ColorType_e eColorType)
{
    switch (eColorType)
    {
        case E_MI_HDMI_COLOR_TYPE_RGB444:
            return "RGB444";
        case E_MI_HDMI_COLOR_TYPE_YCBCR422:
            return "YUV422";
        case E_MI_HDMI_COLOR_TYPE_YCBCR444:
            return "YUV444";
        case E_MI_HDMI_COLOR_TYPE_YCBCR420:
            return "YUV420";
        default:
            return "Unkown";
    }
}

static const char *_MI_HDMI_OutputModeName(MI_HDMI_OutputMode_e eOutputMode)
{
    switch (eOutputMode)
    {
        case E_MI_HDMI_OUTPUT_MODE_HDMI:
            return "HDMI";
        case E_MI_HDMI_OUTPUT_MODE_HDMI_HDCP:
            return "HDMI_HDCP";
        case E_MI_HDMI_OUTPUT_MODE_DVI:
            return "DVI";
        case E_MI_HDMI_OUTPUT_MODE_DVI_HDCP:
            return "DVI_HDCP";
        default:
            return "Unkown";
    }
}

static const char *_MI_HDMI_DeepColorName(MI_HDMI_DeepColor_e eDeepColor)
{
    switch (eDeepColor)
    {
        case E_MI_HDMI_DEEP_COLOR_24BIT:
            return "24Bit";
        case E_MI_HDMI_DEEP_COLOR_30BIT:
            return "30Bit";
        case E_MI_HDMI_DEEP_COLOR_36BIT:
            return "36Bit";
        case E_MI_HDMI_DEEP_COLOR_48BIT:
            return "48Bit";
        default:
            return "Unkown";
    }
}

static const char *_MI_HDMI_TimingName(MI_HDMI_TimingType_e eTimingType)
{
    switch (eTimingType)
    {
        case E_MI_HDMI_TIMING_480_60P:
            return "720x480P@60";
        case E_MI_HDMI_TIMING_576_50P:
            return "720x576P@50";
        case E_MI_HDMI_TIMING_720_50P:
            return "1280x720P@50";
        case E_MI_HDMI_TIMING_720_60P:
            return "1280x720P@60";
        case E_MI_HDMI_TIMING_1080_50P:
            return "1920x1080P@50";
        case E_MI_HDMI_TIMING_1080_60P:
            return "1920x1080P@60";
        case E_MI_HDMI_TIMING_1080_30P:
            return "1920x1080P@30";
        case E_MI_HDMI_TIMING_1080_25P:
            return "1920x1080P@25";
        case E_MI_HDMI_TIMING_1080_24P:
            return "1920x1080P@24";
        case E_MI_HDMI_TIMING_4K2K_30P:
            return "4k2k@30";
        case E_MI_HDMI_TIMING_1440_30P:
            return "2560x1440@30";
        case E_MI_HDMI_TIMING_1024x768_60P:
            return "1024x768@60";
        case E_MI_HDMI_TIMING_1280x1024_60P:
            return "1280x1024@60";
        case E_MI_HDMI_TIMING_1440x900_60P:
            return "1440x900@60";
        case E_MI_HDMI_TIMING_1600x1200_60P:
            return "1600x1200@60";
        case E_MI_HDMI_TIMING_1280x800_60P:
            return "1280x800@60";
        case E_MI_HDMI_TIMING_1366x768_60P:
            return "1366x768@60";
        case E_MI_HDMI_TIMING_1680x1050_60P:
            return "1680x1050@60";
        default:
            return "UnKown";
    }
}

static const char *_MI_HDMI_SampleRateName(MI_HDMI_SampleRate_e eSampleRate)
{
    switch (eSampleRate)
    {
        case E_MI_HDMI_AUDIO_SAMPLERATE_32K:
            return "32K";
        case E_MI_HDMI_AUDIO_SAMPLERATE_44K:
            return "44K";
        case E_MI_HDMI_AUDIO_SAMPLERATE_48K:
            return "48K";
        case E_MI_HDMI_AUDIO_SAMPLERATE_88K:
            return "88K";
        case E_MI_HDMI_AUDIO_SAMPLERATE_96K:
            return "96K";
        case E_MI_HDMI_AUDIO_SAMPLERATE_176K:
            return "176K";
        case E_MI_HDMI_AUDIO_SAMPLERATE_192K:
            return "192K";
        default:
            return "Unkown";
    }
}

static const char *_MI_HDMI_BitDepthName(MI_HDMI_BitDepth_e eBitDepth)
{
    switch (eBitDepth)
    {
        case E_MI_HDMI_BIT_DEPTH_8:
            return "8Bit";
        case E_MI_HDMI_BIT_DEPTH_16:
            return "16Bit";
        case E_MI_HDMI_BIT_DEPTH_18:
            return "18Bit";
        case E_MI_HDMI_BIT_DEPTH_20:
            return "20Bit";
        case E_MI_HDMI_BIT_DEPTH_24:
            return "24Bit";
        case E_MI_HDMI_BIT_DEPTH_32:
            return "32Bit";
        default:
            return "Unkown";
    }
}

static const char *_MI_HDMI_CodeTypeName(MI_HDMI_AudioCodeType_e eCodeType)
{
    return eCodeType == E_MI_HDMI_ACODE_PCM ? "PCM" : eCodeType == E_MI_HDMI_ACODE_NON_PCM ? "NON_PCM" : "Unkown";
}

static MhaHdmitxTimingResType_e Get_MHAL_Timing(MI_HDMI_TimingType_e eTimingType)
{
    switch (eTimingType)
    {
        case E_MI_HDMI_TIMING_480_60I:
        case E_MI_HDMI_TIMING_480_60P:
            return E_MHAL_HDMITX_RES_720X480P_60HZ;
        case E_MI_HDMI_TIMING_576_50I:
        case E_MI_HDMI_TIMING_576_50P:
            return E_MHAL_HDMITX_RES_720X576P_50HZ;
        case E_MI_HDMI_TIMING_720_50P:
            return E_MHAL_HDMITX_RES_1280X720P_50HZ;
        case E_MI_HDMI_TIMING_720_60P:
            return E_MHAL_HDMITX_RES_1280X720P_60HZ;
        case E_MI_HDMI_TIMING_1080_50I:
        case E_MI_HDMI_TIMING_1080_50P:
            return E_MHAL_HDMITX_RES_1920X1080P_50HZ;
        case E_MI_HDMI_TIMING_1080_60I:
        case E_MI_HDMI_TIMING_1080_60P:
            return E_MHAL_HDMITX_RES_1920X1080P_60HZ;
        case E_MI_HDMI_TIMING_1080_30P:
            return E_MHAL_HDMITX_RES_1920X1080P_30HZ;
        case E_MI_HDMI_TIMING_1080_25P:
            return E_MHAL_HDMITX_RES_1920X1080P_25HZ;
        case E_MI_HDMI_TIMING_1080_24P:
            return E_MHAL_HDMITX_RES_1920X1080P_24HZ;
        case E_MI_HDMI_TIMING_4K2K_30P:
            return E_MHAL_HDMITX_RES_3840X2160P_30HZ;
        case E_MI_HDMI_TIMING_1440_30P:
            return E_MHAL_HDMITX_RES_2560X1440P_30HZ;
        case E_MI_HDMI_TIMING_4K2K_25P:
            return E_MHAL_HDMITX_RES_3840X2160P_25HZ;
        case E_MI_HDMI_TIMING_4K2K_60P:
            return E_MHAL_HDMITX_RES_3840X2160P_60HZ;
        case E_MI_HDMI_TIMING_4K2K_24P:
            return E_MHAL_HDMITX_RES_3840X2160P_24HZ;
        case E_MI_HDMI_TIMING_4K2K_50P:
            return E_MHAL_HDMITX_RES_3840X2160P_50HZ;
        case E_MI_HDMI_TIMING_1024x768_60P:
            return E_MHAL_HDMITX_RES_1024X768P_60HZ;
        case E_MI_HDMI_TIMING_1280x1024_60P:
            return E_MHAL_HDMITX_RES_1280X1024P_60HZ;
        case E_MI_HDMI_TIMING_1440x900_60P:
            return E_MHAL_HDMITX_RES_1440X900P_60HZ;
        case E_MI_HDMI_TIMING_1600x1200_60P:
            return E_MHAL_HDMITX_RES_1600X1200P_60HZ;
        case E_MI_HDMI_TIMING_1280x800_60P:
            return E_MHAL_HDMITX_RES_1280X800P_60HZ;
        case E_MI_HDMI_TIMING_1366x768_60P:
            return E_MHAL_HDMITX_RES_1366X768P_60HZ;
        case E_MI_HDMI_TIMING_1680x1050_60P:
            return E_MHAL_HDMITX_RES_1680X1050P_60HZ;
        default:
            return E_MHAL_HDMITX_RES_MAX;
    }
}

static MhalHdmitxAudioFreqType_e Get_MHAL_AUDIOSR(MI_HDMI_SampleRate_e eSampleRate)
{
    switch (eSampleRate)
    {
        case E_MI_HDMI_AUDIO_SAMPLERATE_UNKNOWN:
            return E_MHAL_HDMITX_AUDIO_FREQ_NO_SIG;
        case E_MI_HDMI_AUDIO_SAMPLERATE_32K:
            return E_MHAL_HDMITX_AUDIO_FREQ_32K;
        case E_MI_HDMI_AUDIO_SAMPLERATE_44K:
            return E_MHAL_HDMITX_AUDIO_FREQ_44K;
        case E_MI_HDMI_AUDIO_SAMPLERATE_48K:
            return E_MHAL_HDMITX_AUDIO_FREQ_48K;
        case E_MI_HDMI_AUDIO_SAMPLERATE_88K:
            return E_MHAL_HDMITX_AUDIO_FREQ_88K;
        case E_MI_HDMI_AUDIO_SAMPLERATE_96K:
            return E_MHAL_HDMITX_AUDIO_FREQ_96K;
        case E_MI_HDMI_AUDIO_SAMPLERATE_176K:
            return E_MHAL_HDMITX_AUDIO_FREQ_176K;
        case E_MI_HDMI_AUDIO_SAMPLERATE_192K:
            return E_MHAL_HDMITX_AUDIO_FREQ_192K;
        default:
            DBG_WRN(362, "Wrong Mode of MI_HDMI_SampleRate_e (%d)\n", eSampleRate);
            return MI_ERR_HDMI_UNSUPPORT_AFREQ;
    }
}

static MhalHdmitxColorType_e Get_MHAL_ColorFormat(MI_HDMI_ColorType_e eColorType)
{
    switch (eColorType)
    {
        case E_MI_HDMI_COLOR_TYPE_RGB444:
            return E_MHAL_HDMITX_COLOR_RGB444;
        case E_MI_HDMI_COLOR_TYPE_YCBCR422:
            return E_MHAL_HDMITX_COLOR_YUV422;
        case E_MI_HDMI_COLOR_TYPE_YCBCR444:
            return E_MHAL_HDMITX_COLOR_YUV444;
        case E_MI_HDMI_COLOR_TYPE_YCBCR420:
            return E_MHAL_HDMITX_COLOR_YUV420;
        default:
            DBG_WRN(380, "Wrong Mode of MI_HDMI_ColorType_e (%d) \n", eColorType);
            return MI_HDMI_WRONG_COLOR;
    }
}

static MhalHdmitxColorDepthType_e Get_MHAL_CDVAL(MI_HDMI_DeepColor_e eDeepColor)
{
    switch (eDeepColor)
    {
        case E_MI_HDMI_DEEP_COLOR_24BIT:
            return E_MHAL_HDMITX_CD_24_BITS;
        case E_MI_HDMI_DEEP_COLOR_30BIT:
            return E_MHAL_HDMITX_CD_30_BITS;
        case E_MI_HDMI_DEEP_COLOR_36BIT:
            return E_MHAL_HDMITX_CD_36_BITS;
        case E_MI_HDMI_DEEP_COLOR_48BIT:
            return E_MHAL_HDMITX_CD_48_BITS;
        case E_MI_HDMI_DEEP_COLOR_MAX:
            return E_MHAL_HDMITX_CD_NO_ID;
        default:
            DBG_WRN(400, "Wrong Mode of MI_HDMI_DeepColor_e (%d)\n", eDeepColor);
            return MI_HDMI_WRONG_DEPTH;
    }
}

static MhalHdmitxOutpuModeType_e Get_MHAL_OUTPUTMODE(MI_HDMI_OutputMode_e eOutputMode)
{
    switch (eOutputMode)
    {
        case E_MI_HDMI_OUTPUT_MODE_HDMI:
            return E_MHAL_HDMITX_OUTPUT_MODE_HDMI;
        case E_MI_HDMI_OUTPUT_MODE_HDMI_HDCP:
            return E_MHAL_HDMITX_OUTPUT_MODE_HDMI_HDCP;
        case E_MI_HDMI_OUTPUT_MODE_DVI:
            return E_MHAL_HDMITX_OUTPUT_MODE_DVI;
        case E_MI_HDMI_OUTPUT_MODE_DVI_HDCP:
            return E_MHAL_HDMITX_OUTPUT_MODE_DVI_HDCP;
        default:
            DBG_WRN(418, "Wrong Mode of MI_HDMI_OutputMode_e (%d)\n", eOutputMode);
            return MI_HDMI_WRONG_MODE;
    }
}

static void _mi_Hdmi_SetAvOnOff(MI_HDMI_Dev_t *pstDev, MI_BOOL bAvOnOff)
{
    MhalHdmitxMuteConfig_t stMuteCfg;

    DBG_INFO(484, " bAvOnOff:%d \n", bAvOnOff);
    if (pstDev->bAvOn == bAvOnOff)
    {
        DBG_INFO(488, "Already %s \n", bAvOnOff ? "AvOn" : "AvOff");
        return;
    }
    stMuteCfg.enType = E_MHAL_HDMITX_MUTE_VIDEO | E_MHAL_HDMITX_MUTE_AUDIO;
    stMuteCfg.bMute = !bAvOnOff;
    MhalHdmitxSetMute(pstDev->pHalCtx, &stMuteCfg);
    pstDev->bAvOn = bAvOnOff;
}

static void _mi_Hdmi_SetAvMute(MI_HDMI_Dev_t *pstDev, MI_BOOL bMute)
{
    MhalHdmitxMuteConfig_t stMuteCfg;

    DBG_INFO(502, " bMute:%d\n", bMute);
    if (pstDev->bAvMute == bMute)
    {
        DBG_INFO(506, "Already %s\n", bMute ? "Muted" : "unMuted");
        return;
    }
    stMuteCfg.enType = E_MHAL_HDMITX_MUTE_AVMUTE;
    stMuteCfg.bMute = bMute ? 1 : 0;
    MhalHdmitxSetMute(pstDev->pHalCtx, &stMuteCfg);
    pstDev->bAvMute = bMute;
}

static void _mi_Hdmi_SetAttrBegin(MI_HDMI_Dev_t *pstDev)
{
    DBG_INFO(519, "\n");
    MhalHdmitxSetAttrBegin(pstDev->pHalCtx);
}

static void _mi_Hdmi_SetAttr(MI_HDMI_Dev_t *pstDev)
{
    MhalHdmitxAttrConfig_t stAttrCfg;
    MI_HDMI_VideoAttr_t *pstVideo = &pstDev->stAttr.stVideoAttr;
    MI_HDMI_AudioAttr_t *pstAudio = &pstDev->stAttr.stAudioAttr;

    DBG_INFO(529, "\n");
    stAttrCfg.bVideoEn = pstVideo->bEnableVideo ? 1 : 0;
    stAttrCfg.enInColor = Get_MHAL_ColorFormat(pstDev->eInColor);
    stAttrCfg.enOutColor = Get_MHAL_ColorFormat(pstVideo->eColorType);
    stAttrCfg.enOutputMode = Get_MHAL_OUTPUTMODE(pstVideo->eOutputMode);
    stAttrCfg.enColorDepth = Get_MHAL_CDVAL(pstVideo->eDeepColorMode);
    stAttrCfg.enTiming = Get_MHAL_Timing(pstVideo->eTimingType);
    DBG_INFO(543, "Video: En[%s], InColor[%s], OutColor[%s], OutputMode[%s], eColorDepth[%s], enTiming[%s]\n",
             pstVideo->bEnableVideo ? "Yes" : "No", _MI_HDMI_ColorName(pstDev->eInColor),
             _MI_HDMI_ColorName(pstVideo->eColorType), _MI_HDMI_OutputModeName(pstVideo->eOutputMode),
             _MI_HDMI_DeepColorName(pstVideo->eDeepColorMode), _MI_HDMI_TimingName(pstVideo->eTimingType));

    stAttrCfg.bAudioEn = pstAudio->bEnableAudio ? 1 : 0;
    stAttrCfg.enAudioFreq = Get_MHAL_AUDIOSR(pstAudio->eSampleRate);
    stAttrCfg.enAudioCh = pstAudio->bIsMultiChannel == TRUE ? E_MHAL_HDMITX_AUDIO_CH_8 : E_MHAL_HDMITX_AUDIO_CH_2;
    stAttrCfg.enAudioFmt = E_MHAL_HDMITX_AUDIO_FORMAT_PCM;
    stAttrCfg.enAudioCode = pstAudio->eCodeType == E_MI_HDMI_ACODE_NON_PCM ? E_MHAL_HDMITX_AUDIO_CODING_NONPCM
                                                                           : E_MHAL_HDMITX_AUDIO_CODING_PCM;
    DBG_INFO(555, "Audio: En[%s], Freq[%s], MultiChn[%s], Fmt[%s], Codec[%s]\n", pstAudio->bEnableAudio ? "Yes" : "No",
             _MI_HDMI_SampleRateName(pstAudio->eSampleRate), pstAudio->bIsMultiChannel ? "Yes" : "No", "PCM",
             _MI_HDMI_CodeTypeName(pstAudio->eCodeType));
    MhalHdmitxSetAttr(pstDev->pHalCtx, &stAttrCfg);
}

static void _mi_Hdmi_SetAttrEnd(MI_HDMI_Dev_t *pstDev)
{
    DBG_INFO(562, "\n");
    MhalHdmitxSetAttrEnd(pstDev->pHalCtx);
}

static void _mi_Hdmi_SetSignalOnOff(MI_HDMI_Dev_t *pstDev, MI_BOOL bTMdsOnOff)
{
    MhalHdmitxSignalConfig_t stSignalCfg;

    DBG_INFO(575, " bTMdsOnOff:%d \n", bTMdsOnOff);
    if (pstDev->bSignalOn == bTMdsOnOff)
    {
        DBG_INFO(578, "Already %s\n", bTMdsOnOff ? "Turn On" : "Turn Off");
        return;
    }
    stSignalCfg.bEn = bTMdsOnOff ? 1 : 0;
    MhalHdmitxSetSignal(pstDev->pHalCtx, &stSignalCfg);
    pstDev->bSignalOn = bTMdsOnOff;
}

static MI_S32 _mi_Hdmi_GetEdid(MI_HDMI_Dev_t *pstDev, MI_U8 u8BlockId, MI_U8 *pu8Data)
{
    MI_S32 s32Ret;
    MhalHdmitxSinkInfoConfig_t stSinkInfo;

    stSinkInfo.enType = E_MHAL_HDMITX_SINK_INFO_EDID_DATA;
    stSinkInfo.stInfoUnit.stEdidData.u8BlockId = u8BlockId;
    s32Ret = MhalHdmitxGetSinkInfo(pstDev->pHalCtx, &stSinkInfo);
    if (s32Ret == E_MHAL_HDMITX_RET_SUCCESS)
        memcpy(pu8Data, stSinkInfo.stInfoUnit.stEdidData.au8EdidData, MI_HDMI_EDID_BLOCK_SIZE);
    return s32Ret;
}

/* The colour for the monitor: RGB always works, and DVI has nothing else. */
static void _MI_HDMI_ChkColorFormatForSpecTiming(MI_HDMI_Dev_t *pstDev)
{
    MI_HDMI_VideoAttr_t *pstVideo = &pstDev->stAttr.stVideoAttr;
    MhalHdmitxSinkInfoConfig_t stSinkInfo;
    MhalHdmitxColorType_e eSinkColor;

    pstDev->eInColor = E_MI_HDMI_COLOR_TYPE_RGB444;
    if (pstVideo->eOutputMode == E_MI_HDMI_OUTPUT_MODE_DVI || pstVideo->eOutputMode == E_MI_HDMI_OUTPUT_MODE_DVI_HDCP)
    {
        pstVideo->eColorType = E_MI_HDMI_COLOR_TYPE_RGB444;
        return;
    }
    stSinkInfo.enType = E_MHAL_HDMITX_SINK_INFO_COLOR_FORMAT;
    stSinkInfo.stInfoUnit.stColoFmt.enTiming = Get_MHAL_Timing(pstVideo->eTimingType);
    if (MhalHdmitxGetSinkInfo(pstDev->pHalCtx, &stSinkInfo) != E_MHAL_HDMITX_RET_SUCCESS)
    {
        DBG_ERR(1204, "Failed To Check Color Format\n");
        return;
    }
    eSinkColor = stSinkInfo.stInfoUnit.stColoFmt.enColor;
    if (eSinkColor & (E_MHAL_HDMITX_COLOR_YUV444 | E_MHAL_HDMITX_COLOR_YUV422))
        pstVideo->eColorType = E_MI_HDMI_COLOR_TYPE_YCBCR444;
    else if (eSinkColor & E_MHAL_HDMITX_COLOR_YUV420)
        pstVideo->eColorType = E_MI_HDMI_COLOR_TYPE_YCBCR420;
    else
        pstVideo->eColorType = E_MI_HDMI_COLOR_TYPE_RGB444;
}

MI_BOOL MI_HDMI_SupportTimimg(MI_HDMI_TimingType_e eTimingType)
{
    switch (eTimingType)
    {
        case E_MI_HDMI_TIMING_480_60P:
        case E_MI_HDMI_TIMING_576_50P:
        case E_MI_HDMI_TIMING_720_50P:
        case E_MI_HDMI_TIMING_720_60P:
        case E_MI_HDMI_TIMING_1080_50P:
        case E_MI_HDMI_TIMING_1080_60P:
        case E_MI_HDMI_TIMING_1080_30P:
        case E_MI_HDMI_TIMING_1080_25P:
        case E_MI_HDMI_TIMING_1080_24P:
        case E_MI_HDMI_TIMING_4K2K_30P:
        case E_MI_HDMI_TIMING_1440_30P:
        case E_MI_HDMI_TIMING_1024x768_60P:
        case E_MI_HDMI_TIMING_1280x1024_60P:
        case E_MI_HDMI_TIMING_1440x900_60P:
        case E_MI_HDMI_TIMING_1600x1200_60P:
        case E_MI_HDMI_TIMING_1280x800_60P:
        case E_MI_HDMI_TIMING_1366x768_60P:
        case E_MI_HDMI_TIMING_1680x1050_60P:
            return TRUE;
        default:
            return FALSE;
    }
}

static MI_S32 _MI_HDMI_IMPL_GetCapability(MI_SYS_DEBUG_HANDLE_t stHandle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_HDMI_Dev_t *pstDev = &_gstHdmiModule.astDev[u32DevId];
    MI_HDMI_VideoAttr_t *pstVideo = &pstDev->stAttr.stVideoAttr;
    MI_HDMI_AudioAttr_t *pstAudio = &pstDev->stAttr.stAudioAttr;
    MI_HDMI_EnInfoFrame_t *pstEnInfo = &pstDev->stAttr.stEnInfoFrame;

    stHandle.OnPrintOut(stHandle, "\n--------------------------------------- HDMI%d Dev Info -------------------------------------\n", u32DevId);
    stHandle.OnPrintOut(stHandle, "Hdmi Module swVerion = 0x%x\n\n", _gstHdmiModule.u32Version);
    stHandle.OnPrintOut(stHandle, "%8s %13s %10s %10s %12s %9s\n", "InitFlag", "bHdmiTxRuning", "PowerOnOff", "bSignalOnOff", "IsbAvMute", "bAvOnOff");
    stHandle.OnPrintOut(stHandle, "%8s %13s %10s %10s %12s %9s\n\n", _gstHdmiModule.bInited ? "Init" : "UnInit",
                        pstDev->bOpened ? "Open" : "Close", pstDev->bPowerOn ? "On" : "Off", pstDev->bSignalOn ? "On" : "Off",
                        pstDev->bAvMute ? "Mute" : "UnMute", pstDev->bAvOn ? "On" : "Off");
    stHandle.OnPrintOut(stHandle, "%11s %12s %10s %7s %8s %14s\n", "EnableVideo", "TimingType", "OutputMode", "InColor", "OutColor", "DeepColorMode");
    stHandle.OnPrintOut(stHandle, "%11s %12s %10s %7s %8s %14s\n\n", pstVideo->bEnableVideo ? "Enable" : "Disable",
                        _MI_HDMI_TimingName(pstVideo->eTimingType), _MI_HDMI_OutputModeName(pstVideo->eOutputMode),
                        _MI_HDMI_ColorName(pstDev->eInColor), _MI_HDMI_ColorName(pstVideo->eColorType),
                        _MI_HDMI_DeepColorName(pstVideo->eDeepColorMode));
    stHandle.OnPrintOut(stHandle, "%11s %14s %8s %8s %11s\n", "EnableAudio", "IsMultiChannel", "BitDepth", "CodeType", "SampleRate");
    stHandle.OnPrintOut(stHandle, "%11s %14s %8s %8s %11s\n\n", pstAudio->bEnableAudio ? "Enable" : "Disable",
                        pstAudio->bIsMultiChannel ? "Yes" : "No", _MI_HDMI_BitDepthName(pstAudio->eBitDepth),
                        _MI_HDMI_CodeTypeName(pstAudio->eCodeType), _MI_HDMI_SampleRateName(pstAudio->eSampleRate));
    stHandle.OnPrintOut(stHandle, "%22s %22s %22s\n", "bEnableAviInfoFrame", "bEnableAudInfoFrame", "bEnableSpdInfoFrame");
    stHandle.OnPrintOut(stHandle, "%22s %22s %22s\n", pstEnInfo->bEnableAviInfoFrame ? "true" : "false",
                        pstEnInfo->bEnableAudInfoFrame ? "true" : "false", pstEnInfo->bEnableSpdInfoFrame ? "true" : "false");
    return MI_SUCCESS;
}

static MI_S32 _MI_HDMI_IMPL_CmdSetHdmiMode(MI_SYS_DEBUG_HANDLE_t stHandle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_HDMI_Dev_t *pstDev = &_gstHdmiModule.astDev[0];
    MI_HDMI_OutputMode_e eOutputMode;

    CHECK_DEVID(761, u32DevId);
    if (argc < 2)
        return E_MI_ERR_FAILED;
    if (strcmp(argv[1], "hdmi") == 0)
        eOutputMode = E_MI_HDMI_OUTPUT_MODE_HDMI;
    else if (strcmp(argv[1], "dvi") == 0)
        eOutputMode = E_MI_HDMI_OUTPUT_MODE_DVI;
    else
        return E_MI_ERR_FAILED;
    if (!pstDev->bPowerOn)
    {
        DBG_WRN(765, "Module is NOT Started!\n");
        return MI_ERR_HDMI_NOT_INIT;
    }
    _mi_Hdmi_SetAvMute(pstDev, TRUE);
    _mi_Hdmi_SetSignalOnOff(pstDev, FALSE);
    _mi_Hdmi_SetAvOnOff(pstDev, FALSE);
    _mi_Hdmi_SetAttrBegin(pstDev);
    pstDev->stAttr.stVideoAttr.eOutputMode = eOutputMode;
    _MI_HDMI_ChkColorFormatForSpecTiming(pstDev);
    _mi_Hdmi_SetAttr(pstDev);
    _mi_Hdmi_SetAttrEnd(pstDev);
    _mi_Hdmi_SetSignalOnOff(pstDev, TRUE);
    _mi_Hdmi_SetAvOnOff(pstDev, TRUE);
    _mi_Hdmi_SetAvMute(pstDev, FALSE);
    return MI_SUCCESS;
}

static MI_S32 _MI_HDMI_IMPL_CmdGetEdid(MI_SYS_DEBUG_HANDLE_t stHandle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret, i;
    MI_U16 u16BlockId;
    MI_U8 au8Edid[MI_HDMI_EDID_BLOCK_SIZE];

    memset(au8Edid, 0, sizeof(au8Edid));
    CHECK_INIT(797);
    CHECK_DEVID(798, u32DevId);
    if (argc < 2)
        return E_MI_ERR_FAILED;
    u16BlockId = simple_strtoul(argv[1], NULL, 10);
    if (u16BlockId > 1)
        return E_MI_ERR_FAILED;
    s32Ret = _mi_Hdmi_GetEdid(&_gstHdmiModule.astDev[0], u16BlockId, au8Edid);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(807, "Failed To Get Edid(%d) (0x%x)!\n", u16BlockId, s32Ret);
        return MI_ERR_HDMI_DRV_FAILED;
    }
    stHandle.OnPrintOut(stHandle, ">>>> MI HDMI EDID: %d\n", u16BlockId);
    for (i = 0; i < MI_HDMI_EDID_BLOCK_SIZE; i++)
    {
        if (i % 16 == 0 && i != 0)
            stHandle.OnPrintOut(stHandle, "\n");
        stHandle.OnPrintOut(stHandle, " 0x%02x", au8Edid[i]);
    }
    stHandle.OnPrintOut(stHandle, "\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_HDMI_IMPL_CmdSetSignal(MI_SYS_DEBUG_HANDLE_t stHandle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    CHECK_INIT(830);
    CHECK_DEVID(831, u32DevId);
    if (argc < 2)
        return E_MI_ERR_FAILED;
    if (strcmp(argv[1], "On") == 0)
        _mi_Hdmi_SetSignalOnOff(&_gstHdmiModule.astDev[0], TRUE);
    else if (strcmp(argv[1], "Off") == 0)
        _mi_Hdmi_SetSignalOnOff(&_gstHdmiModule.astDev[0], FALSE);
    else
        return E_MI_ERR_FAILED;
    return MI_SUCCESS;
}

static MI_S32 _MI_HDMI_IMPL_CmdSetAvMute(MI_SYS_DEBUG_HANDLE_t stHandle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    if (argc < 2)
        return E_MI_ERR_FAILED;
    if (strcmp(argv[1], "On") == 0)
        MI_HDMI_IMPL_SetAvMute(E_MI_HDMI_ID_0, TRUE);
    else if (strcmp(argv[1], "Off") == 0)
        MI_HDMI_IMPL_SetAvMute(E_MI_HDMI_ID_0, FALSE);
    else
        return E_MI_ERR_FAILED;
    return MI_SUCCESS;
}

static MI_S32 _MI_HDMI_IMPL_CmdGetInfoFrame(MI_SYS_DEBUG_HANDLE_t stHandle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_HDMI_Dev_t *pstDev = &_gstHdmiModule.astDev[u32DevId];

    if (argc < 2)
        return E_MI_ERR_FAILED;
    if (strcmp(argv[1], "avi") == 0)
    {
        MI_HDMI_AviInfoFrameVer_t stAvi = pstDev->stAviInfoFrame;

        stHandle.OnPrintOut(stHandle, "\n----------------------------------------- AviInfoFrame -------------------------------------------\n\n");
        stHandle.OnPrintOut(stHandle, "%19s %7s %10s %12s\n", "bEnableAfdOverWrite", "A0Value", "eColorType", "eColorimetry");
        stHandle.OnPrintOut(stHandle, "%19d %7d %10d %12d\n", stAvi.bEnableAfdOverWrite, stAvi.A0Value, stAvi.eColorType, stAvi.eColorimetry);
        stHandle.OnPrintOut(stHandle, "%15s %14s %12s\n", "eExtColorimetry", "eYccQuantRange", "eTimingType");
        stHandle.OnPrintOut(stHandle, "%15d %14d %12d\n", stAvi.eExtColorimetry, stAvi.eYccQuantRange, stAvi.eTimingType);
        stHandle.OnPrintOut(stHandle, "%9s %9s %12s\n", "eAfdRatio", "eScanInfo", "eAspectRatio");
        stHandle.OnPrintOut(stHandle, "%9d %9d %12d\n", stAvi.eAfdRatio, stAvi.eScanInfo, stAvi.eAspectRatio);
        stHandle.OnPrintOut(stHandle, "\n----------------------------------------- AviInfoFrame -------------------------------------------\n");
    }
    else if (strcmp(argv[1], "audio") == 0)
    {
        MI_HDMI_AudInfoFrameVer_t stAud = pstDev->stAudInfoFrame;

        stHandle.OnPrintOut(stHandle, "\n----------------------------------------- AudioInfoFrame -------------------------------------------\n\n");
        stHandle.OnPrintOut(stHandle, "%15s %14s %11s\n", "u32ChannelCount", "eAudioCodeType", "eSampleRate");
        stHandle.OnPrintOut(stHandle, "%15d %14d %11d\n", stAud.u32ChannelCount, stAud.eAudioCodeType, stAud.eSampleRate);
        stHandle.OnPrintOut(stHandle, "\n----------------------------------------- AudioInfoFrame -------------------------------------------\n");
    }
    else if (strcmp(argv[1], "spd") == 0)
    {
        MI_HDMI_SpdInfoFrame_t stSpd = pstDev->stSpdInfoFrame;
        MI_U8 *n = stSpd.au8VendorName;
        MI_U8 *d = stSpd.au8ProductDescription;

        stHandle.OnPrintOut(stHandle, "\n----------------------------------------- SpdInfoFrame -------------------------------------------\n\n");
        stHandle.OnPrintOut(stHandle, "au8VendorName:\n");
        stHandle.OnPrintOut(stHandle, "   0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x\n", n[0], n[1], n[2], n[3], n[4], n[5], n[6], n[7]);
        stHandle.OnPrintOut(stHandle, "au8ProductDescription:\n");
        stHandle.OnPrintOut(stHandle, "   0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x\n", d[0], d[1], d[2], d[3], d[4], d[5], d[6], d[7]);
        stHandle.OnPrintOut(stHandle, "   0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x\n", d[8], d[9], d[10], d[11], d[12], d[13], d[14], d[15]);
        stHandle.OnPrintOut(stHandle, "\n----------------------------------------- SpdInfoFrame -------------------------------------------\n");
    }
    else
    {
        return E_MI_ERR_FAILED;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_HDMI_IMPL_CmdSetInfoFrame(MI_SYS_DEBUG_HANDLE_t stHandle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_HDMI_Dev_t *pstDev = &_gstHdmiModule.astDev[u32DevId];
    MI_HDMI_InfoFrame_t stInfoFrame;
    MI_U16 u16Value, u16Offset;

    memset(&stInfoFrame, 0, sizeof(MI_HDMI_InfoFrame_t));
    if (argc < 4)
        return E_MI_ERR_FAILED;
    if (strcmp(argv[1], "avi") == 0)
    {
        MI_HDMI_AviInfoFrameVer_t *pstAvi = &stInfoFrame.unInforUnit.stAviInfoFrame;

        stInfoFrame.eInfoFrameType = E_MI_HDMI_INFOFRAME_TYPE_AVI;
        *pstAvi = pstDev->stAviInfoFrame;
        u16Value = simple_strtoul(argv[3], NULL, 10);
        if (strcmp(argv[2], "bEnableAfdOverWrite") == 0)
            pstAvi->bEnableAfdOverWrite = u16Value;
        else if (strcmp(argv[2], "A0Value") == 0)
            pstAvi->A0Value = u16Value;
        else if (strcmp(argv[2], "eColorType") == 0)
            pstAvi->eColorType = u16Value;
        else if (strcmp(argv[2], "eColorimetry") == 0)
            pstAvi->eColorimetry = u16Value;
        else if (strcmp(argv[2], "eExtColorimetry") == 0)
            pstAvi->eExtColorimetry = u16Value;
        else if (strcmp(argv[2], "eYccQuantRange") == 0)
            pstAvi->eYccQuantRange = u16Value;
        else if (strcmp(argv[2], "eTimingType") == 0)
            pstAvi->eTimingType = u16Value;
        else if (strcmp(argv[2], "eAfdRatio") == 0)
            pstAvi->eAfdRatio = u16Value;
        else if (strcmp(argv[2], "eScanInfo") == 0)
            pstAvi->eScanInfo = u16Value;
        else if (strcmp(argv[2], "eAspectRatio") == 0)
            pstAvi->eAspectRatio = u16Value;
        else
            return E_MI_ERR_FAILED;
    }
    else if (strcmp(argv[1], "audio") == 0)
    {
        MI_HDMI_AudInfoFrameVer_t *pstAud = &stInfoFrame.unInforUnit.stAudInfoFrame;

        stInfoFrame.eInfoFrameType = E_MI_HDMI_INFOFRAME_TYPE_AUDIO;
        *pstAud = pstDev->stAudInfoFrame;
        u16Value = simple_strtoul(argv[3], NULL, 10);
        if (strcmp(argv[2], "u32ChannelCount") == 0)
            pstAud->u32ChannelCount = u16Value;
        else if (strcmp(argv[2], "eAudioCodeType") == 0)
            pstAud->eAudioCodeType = u16Value;
        else if (strcmp(argv[2], "eSampleRate") == 0)
            pstAud->eSampleRate = u16Value;
        else
            return E_MI_ERR_FAILED;
    }
    else if (strcmp(argv[1], "spd") == 0)
    {
        MI_HDMI_SpdInfoFrame_t *pstSpd = &stInfoFrame.unInforUnit.stSpdInfoFrame;

        stInfoFrame.eInfoFrameType = E_MI_HDMI_INFOFRAME_TYPE_SPD;
        *pstSpd = pstDev->stSpdInfoFrame;
        if (argc != 5)
            return E_MI_ERR_FAILED;
        u16Offset = simple_strtoul(argv[3], NULL, 10);
        u16Value = simple_strtoul(argv[4], NULL, 10);
        if (strcmp(argv[2], "au8VendorName") == 0)
        {
            if (u16Offset < 1 || u16Offset > 8)
                return E_MI_ERR_FAILED;
            pstSpd->au8VendorName[u16Offset - 1] = u16Value;
        }
        else if (strcmp(argv[2], "au8ProductDescription") == 0)
        {
            if (u16Offset < 1 || u16Offset > 16)
                return E_MI_ERR_FAILED;
            pstSpd->au8ProductDescription[u16Offset - 1] = u16Value;
        }
        else
        {
            return E_MI_ERR_FAILED;
        }
    }
    else
    {
        return E_MI_ERR_FAILED;
    }
    MI_HDMI_IMPL_SetInfoFrame(E_MI_HDMI_ID_0, &stInfoFrame);
    return MI_SUCCESS;
}

static MI_S32 _MI_HDMI_IMPL_CmdChangeTiming(MI_SYS_DEBUG_HANDLE_t stHandle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_HDMI_TimingType_e eTimingType;
    MI_HDMI_Attr_t stAttr;

    stHandle.OnPrintOut(stHandle, "Argc %d\n", argc);
    if (argc != 2 && argc != 3)
        return E_MI_ERR_FAILED;
    if (strcmp(argv[1], "list") == 0)
    {
        stHandle.OnPrintOut(stHandle, "Support Timing: \n");
        stHandle.OnPrintOut(stHandle, "%-4s: %-10s   \n", "Id", "Timing");
        for (eTimingType = 0; eTimingType < E_MI_HDMI_TIMING_MAX; eTimingType++)
        {
            if (MI_HDMI_SupportTimimg(eTimingType))
                stHandle.OnPrintOut(stHandle, "%-4d : %-10s \n", eTimingType, _MI_HDMI_TimingName(eTimingType));
        }
        return MI_SUCCESS;
    }
    if (strcmp(argv[1], "change") != 0)
        return E_MI_ERR_FAILED;
    if (argc != 3)
    {
        stHandle.OnPrintOut(stHandle, "Invalid Arguments\n");
        return MI_SUCCESS;
    }
    eTimingType = simple_strtoul(argv[2], NULL, 10);
    if (!MI_HDMI_SupportTimimg(eTimingType))
    {
        stHandle.OnPrintOut(stHandle, "Not Support Such Timing Id: %d\n", eTimingType);
        return MI_SUCCESS;
    }
    stAttr = _gstHdmiModule.astDev[u32DevId].stAttr;
    stAttr.stVideoAttr.eTimingType = eTimingType;
    MI_HDMI_IMPL_Stop(u32DevId);
    MI_HDMI_IMPL_SetAttr(u32DevId, &stAttr);
    MI_HDMI_IMPL_Start(u32DevId);
    stHandle.OnPrintOut(stHandle, "Change To Timing : %s\n", _MI_HDMI_TimingName(eTimingType));
    return MI_SUCCESS;
}

static const struct
{
    const char *pszName;
    MI_U8 u8MaxPara;
    MI_S32 (*fpExecCmd)(MI_SYS_DEBUG_HANDLE_t, MI_U32, MI_U8, MI_U8 **, void *);
} _astCmd[] = {
    {"getCap", 0, _MI_HDMI_IMPL_GetCapability},
    {"getEdid", 1, _MI_HDMI_IMPL_CmdGetEdid},
    {"setHdmiMode", 1, _MI_HDMI_IMPL_CmdSetHdmiMode},
    {"setSignal", 1, _MI_HDMI_IMPL_CmdSetSignal},
    {"setMute", 1, _MI_HDMI_IMPL_CmdSetAvMute},
    {"getInfoFrame", 1, _MI_HDMI_IMPL_CmdGetInfoFrame},
    {"setInfoFrame", 4, _MI_HDMI_IMPL_CmdSetInfoFrame},
    {"Timing", 2, _MI_HDMI_IMPL_CmdChangeTiming},
};

/*
 * DeInit removes the /proc file with the lock held and waits for its readers,
 * so these must not wait for the lock.
 */
static MI_BOOL _MI_HDMI_ProcLock(MI_SYS_DEBUG_HANDLE_t stHandle)
{
    if (MI_HDMI_TryLock())
        return TRUE;
    stHandle.OnPrintOut(stHandle, "mi_hdmi is busy, try again\n");
    return FALSE;
}

static MI_S32 _MI_HDMI_IMPL_Cmd(MI_SYS_DEBUG_HANDLE_t stHandle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U32 i;

    if (!_MI_HDMI_ProcLock(stHandle))
        return MI_SUCCESS;
    for (i = 0; i < ARRAY_SIZE(_astCmd); i++)
    {
        if (strcmp(argv[0], _astCmd[i].pszName) == 0)
            s32Ret = _astCmd[i].fpExecCmd(stHandle, u32DevId, argc, argv, pUsrData);
    }
    MI_HDMI_Unlock();
    return s32Ret;
}

static MI_S32 _MI_HDMI_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t stHandle, MI_U32 u32DevId, void *pUsrData)
{
    if (!_MI_HDMI_ProcLock(stHandle))
        return MI_SUCCESS;
    _MI_HDMI_IMPL_GetCapability(stHandle, u32DevId, 0, NULL, pUsrData);
    MI_HDMI_Unlock();
    return MI_SUCCESS;
}

static MI_S32 mi_hdmi_OnHelp(MI_SYS_DEBUG_HANDLE_t stHandle, MI_U32 u32DevId, void *pUsrData)
{
    stHandle.OnPrintOut(stHandle, "GetCap: \n");
    stHandle.OnPrintOut(stHandle, "    echo getCap > /proc/mi_modules/mi_hdmi/mi_hdmi%d\n", u32DevId);
    stHandle.OnPrintOut(stHandle, "GetEdid: \n");
    stHandle.OnPrintOut(stHandle, "    echo getEdid blockId[0/1] > /proc/mi_modules/mi_hdmi/mi_hdmi%d\n", u32DevId);
    stHandle.OnPrintOut(stHandle, "SetHdmiMode: \n");
    stHandle.OnPrintOut(stHandle, "    echo setHdmiMode hdmi/dvi > /proc/mi_modules/mi_hdmi/mi_hdmi%d\n", u32DevId);
    stHandle.OnPrintOut(stHandle, "SetSiganal: \n");
    stHandle.OnPrintOut(stHandle, "    echo setSignal On/Off > /proc/mi_modules/mi_hdmi/mi_hdmi%d\n", u32DevId);
    stHandle.OnPrintOut(stHandle, "SetMute: \n");
    stHandle.OnPrintOut(stHandle, "    echo setMute On/Off > /proc/mi_modules/mi_hdmi/mi_hdmi%d\n", u32DevId);
    stHandle.OnPrintOut(stHandle, "GetInfoFrame: \n");
    stHandle.OnPrintOut(stHandle, "    echo getInfoFrame avi/audio/spd > /proc/mi_modules/mi_hdmi/mi_hdmi%d\n", u32DevId);
    stHandle.OnPrintOut(stHandle, "SetInfoFrame: \n");
    stHandle.OnPrintOut(stHandle, "    echo setInfoFrame avi/audio/spd name (offset) value > /proc/mi_modules/mi_hdmi/mi_hdmi%d\n", u32DevId);
    stHandle.OnPrintOut(stHandle, "Timing: \n");
    stHandle.OnPrintOut(stHandle, "    echo Timing list/(change timmingId) > /proc/mi_modules/mi_hdmi/mi_hdmi%d\n", u32DevId);
    return MI_SUCCESS;
}

static MI_S32 _mi_Moduledev_RegisterDev(MI_HDMI_Dev_t *pstDev)
{
    mi_sys_ModuleDevInfo_t stModInfo;
    mi_sys_ModuleDevProcfsOps_t stProcfsOps;
    MI_SYS_DRV_HANDLE hDev;
    MI_U32 i;

    memset(&stModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    stModInfo.eModuleId = E_MI_MODULE_ID_HDMI;
    stModInfo.u32DevId = pstDev->u32DevId;

    memset(&stProcfsOps, 0, sizeof(mi_sys_ModuleDevProcfsOps_t));
    stProcfsOps.OnDumpDevAttr = _MI_HDMI_IMPL_OnDumpDevAttr;
    stProcfsOps.OnHelp = mi_hdmi_OnHelp;
    hDev = mi_sys_RegisterDev(&stModInfo, NULL, &stProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (!hDev)
        return MI_ERR_HDMI_DRV_FAILED;
    for (i = 0; i < ARRAY_SIZE(_astCmd); i++)
        mi_sys_RegistCommand((MI_U8 *)_astCmd[i].pszName, _astCmd[i].u8MaxPara, _MI_HDMI_IMPL_Cmd, hDev);
    pstDev->hDevSysHandle = hDev;
    DBG_INFO(1146, "DevHdl = %p\n", pstDev->hDevSysHandle);
    return MI_SUCCESS;
}

MI_S32 MI_HDMI_IMPL_Init(void)
{
    MI_S32 s32Ret;
    MI_HDMI_Dev_t *pstDev = &_gstHdmiModule.astDev[0];

    if (_gstHdmiModule.bInited)
    {
        DBG_INFO(1293, "Module is %s\n", "Already Inited!");
        return MI_SUCCESS;
    }
    _gstHdmiModule.u32Version = MI_HDMI_VERSION;
    DBG_INFO(1298, "HDMI Version:  %x\n", _gstHdmiModule.u32Version);

    pstDev->stAttr.stVideoAttr.bEnableVideo = TRUE;
    pstDev->stAttr.stVideoAttr.eTimingType = E_MI_HDMI_TIMING_1080_60P;
    pstDev->stAttr.stVideoAttr.eOutputMode = E_MI_HDMI_OUTPUT_MODE_HDMI;
    pstDev->stAttr.stVideoAttr.eColorType = E_MI_HDMI_COLOR_TYPE_YCBCR444;
    pstDev->stAttr.stVideoAttr.eDeepColorMode = E_MI_HDMI_DEEP_COLOR_30BIT;
    pstDev->stAttr.stAudioAttr.bEnableAudio = TRUE;
    pstDev->stAttr.stAudioAttr.bIsMultiChannel = FALSE;
    pstDev->stAttr.stAudioAttr.eSampleRate = E_MI_HDMI_AUDIO_SAMPLERATE_48K;
    pstDev->stAttr.stAudioAttr.eBitDepth = E_MI_HDMI_BIT_DEPTH_16;
    pstDev->stAttr.stAudioAttr.eCodeType = E_MI_HDMI_ACODE_PCM;
    pstDev->stAttr.stEnInfoFrame.bEnableAviInfoFrame = FALSE;
    pstDev->stAttr.stEnInfoFrame.bEnableAudInfoFrame = FALSE;
    pstDev->stAttr.stEnInfoFrame.bEnableSpdInfoFrame = FALSE;
    pstDev->u32DevId = E_MI_HDMI_ID_0;
    pstDev->bOpened = FALSE;
    pstDev->bPowerOn = FALSE;
    pstDev->bAvMute = TRUE;
    pstDev->bSignalOn = FALSE;
    pstDev->eInColor = E_MI_HDMI_COLOR_TYPE_RGB444;
    s32Ret = _mi_Moduledev_RegisterDev(pstDev);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1331, "Failed To Register Device, DevId[%d], Ret[0x%x].\n", 0, s32Ret);
        return s32Ret;
    }
    s32Ret = MhalHdmitxCreateInstance(&pstDev->pHalCtx, 0);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1337, "Failed To Create Instance, DevId[%d], Ret[0x%x].\n", 0, s32Ret);
        mi_sys_UnRegisterDev(pstDev->hDevSysHandle);
        memset(pstDev, 0, sizeof(MI_HDMI_Dev_t));
        return MI_ERR_HDMI_DRV_FAILED;
    }
    MhalHdmitxSetDebugLevel(pstDev->pHalCtx, 3);
    _gstHdmiModule.bInited = TRUE;
    return s32Ret;
}

MI_S32 MI_HDMI_IMPL_DeInit(void)
{
    MI_S32 s32Ret;
    MI_HDMI_Dev_t *pstDev = &_gstHdmiModule.astDev[0];

    if (!_gstHdmiModule.bInited)
    {
        DBG_INFO(1350, "Module is %s\n", "Already DeInited");
        return MI_SUCCESS;
    }
    if (pstDev->bPowerOn == TRUE)
        MI_HDMI_IMPL_Stop(E_MI_HDMI_ID_0);
    if (pstDev->bOpened == TRUE)
        MI_HDMI_IMPL_Close(E_MI_HDMI_ID_0);
    s32Ret = MhalHdmitxDestroyInstance(pstDev->pHalCtx);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1371, "DestroyInstance Failed, DevId[%d] Ret[0x%x].\n", 0, s32Ret);
        return s32Ret;
    }
    s32Ret = mi_sys_UnRegisterDev(pstDev->hDevSysHandle);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1378, "UnRegister Failed, DevId[%d] Ret[0x%x].\n", 0, s32Ret);
        return s32Ret;
    }
    pstDev->hDevSysHandle = NULL;
    memset(pstDev, 0, sizeof(MI_HDMI_Dev_t));
    _gstHdmiModule.bInited = FALSE;
    return s32Ret;
}

MI_S32 MI_HDMI_IMPL_Open(MI_HDMI_DeviceId_e eHdmi)
{
    MI_HDMI_Dev_t *pstDev = &_gstHdmiModule.astDev[0];
    MhalHdmitxAnaloDrvCurConfig_t stDrvCurCfg = {
        .u8DrvCurTap1Ch0 = 0x14,
        .u8DrvCurTap1Ch1 = 0x14,
        .u8DrvCurTap1Ch2 = 0x14,
        .u8DrvCurTap1Ch3 = 0x14,
    };

    CHECK_INIT(1394);
    CHECK_DEVID(1395, eHdmi);
    DBG_INFO(1397, "\n");
    MhalHdmitxSetAnalogDrvCur(pstDev->pHalCtx, &stDrvCurCfg);
    pstDev->bOpened = TRUE;
    return MI_SUCCESS;
}

MI_S32 MI_HDMI_IMPL_Close(MI_HDMI_DeviceId_e eHdmi)
{
    MI_HDMI_Dev_t *pstDev = &_gstHdmiModule.astDev[0];

    CHECK_INIT(1412);
    CHECK_DEVID(1413, eHdmi);
    DBG_INFO(1415, "\n");
    if (!pstDev->bOpened)
        DBG_INFO(1418, "Device[%d] is Already DisConnect\n", eHdmi);
    if (pstDev->bPowerOn == TRUE)
    {
        DBG_INFO(1423, "Device[%d] is PowerOn, Stop Fisrt!!\n", eHdmi);
        MI_HDMI_IMPL_Stop(eHdmi);
    }
    DBG_INFO(1427, "Device[%d] DisConnect \n", eHdmi);
    pstDev->bOpened = FALSE;
    return MI_SUCCESS;
}

MI_S32 MI_HDMI_IMPL_SetAnalogDrvCurrent(MI_HDMI_DeviceId_e eHdmi, MI_HDMI_AnalogDrvCurrentPd_t *pstAnalogDrvCurrent)
{
    CHECK_INIT(1440);
    CHECK_DEVID(1441, eHdmi);
    BUILD_BUG_ON(sizeof(MI_HDMI_AnalogDrvCurrentPd_t) != sizeof(MhalHdmitxAnaloDrvCurConfig_t));
    return MhalHdmitxSetAnalogDrvCur(_gstHdmiModule.astDev[0].pHalCtx, (MhalHdmitxAnaloDrvCurConfig_t *)pstAnalogDrvCurrent);
}

MI_S32 MI_HDMI_IMPL_SetAttr(MI_HDMI_DeviceId_e eHdmi, MI_HDMI_Attr_t *pstAttr)
{
    MI_HDMI_Dev_t *pstDev = &_gstHdmiModule.astDev[0];
    MhalHdmitxSinkInfoConfig_t stSinkInfo;

    CHECK_INIT(1450);
    CHECK_DEVID(1451, eHdmi);
    CHECK_OPEN(1455, pstDev);
    if (pstDev->bPowerOn)
        DBG_INFO(1461, "Dev[%d] is PowerOn , StopFirst!\n", eHdmi);
    CHECK_PTR(1464, pstAttr);

    if (pstAttr->stVideoAttr.bEnableVideo == TRUE && Get_MHAL_Timing(pstAttr->stVideoAttr.eTimingType) == E_MHAL_HDMITX_RES_MAX)
    {
        DBG_ERR(1470, "Unsupport TimingType %d\n", pstAttr->stVideoAttr.eTimingType);
        return MI_ERR_HDMI_UNSUPPORT_TIMING;
    }
    pstDev->stAttr.stVideoAttr.bEnableVideo = pstAttr->stVideoAttr.bEnableVideo;
    if (pstDev->stAttr.stVideoAttr.bEnableVideo == TRUE)
    {
        if (pstAttr->stVideoAttr.eDeepColorMode < E_MI_HDMI_DEEP_COLOR_MAX)
            pstDev->stAttr.stVideoAttr.eDeepColorMode = pstAttr->stVideoAttr.eDeepColorMode;
        if (pstAttr->stVideoAttr.eOutputMode < E_MI_HDMI_OUTPUT_MODE_MAX)
        {
            /* as the monitor wants it; without an EDID, as the caller does */
            pstDev->stAttr.stVideoAttr.eOutputMode = pstAttr->stVideoAttr.eOutputMode;
            stSinkInfo.enType = E_MHAL_HDMITX_SINK_INFO_HDMI_SUPPORT;
            if (MhalHdmitxGetSinkInfo(pstDev->pHalCtx, &stSinkInfo) != E_MHAL_HDMITX_RET_SUCCESS)
            {
                DBG_WRN(1481, "No EDID, output mode %s\n", _MI_HDMI_OutputModeName(pstAttr->stVideoAttr.eOutputMode));
            }
            else if (stSinkInfo.stInfoUnit.stSupportedHdmi.bSupported)
            {
                if (pstAttr->stVideoAttr.eOutputMode == E_MI_HDMI_OUTPUT_MODE_DVI)
                    pstDev->stAttr.stVideoAttr.eOutputMode = E_MI_HDMI_OUTPUT_MODE_HDMI;
                else if (pstAttr->stVideoAttr.eOutputMode == E_MI_HDMI_OUTPUT_MODE_DVI_HDCP)
                    pstDev->stAttr.stVideoAttr.eOutputMode = E_MI_HDMI_OUTPUT_MODE_HDMI_HDCP;
            }
            else
            {
                if (pstAttr->stVideoAttr.eOutputMode == E_MI_HDMI_OUTPUT_MODE_HDMI)
                    pstDev->stAttr.stVideoAttr.eOutputMode = E_MI_HDMI_OUTPUT_MODE_DVI;
                else if (pstAttr->stVideoAttr.eOutputMode == E_MI_HDMI_OUTPUT_MODE_HDMI_HDCP)
                    pstDev->stAttr.stVideoAttr.eOutputMode = E_MI_HDMI_OUTPUT_MODE_DVI_HDCP;
            }
        }
        pstDev->stAttr.stVideoAttr.eTimingType = pstAttr->stVideoAttr.eTimingType;
        if (pstAttr->stVideoAttr.eColorType < E_MI_HDMI_COLOR_TYPE_MAX)
            pstDev->stAttr.stVideoAttr.eColorType = pstAttr->stVideoAttr.eColorType;
        pstDev->stAttr.stEnInfoFrame = pstAttr->stEnInfoFrame;
    }
    pstDev->stAttr.stAudioAttr.bEnableAudio = pstAttr->stAudioAttr.bEnableAudio;
    if (pstDev->stAttr.stAudioAttr.bEnableAudio == TRUE)
    {
        pstDev->stAttr.stAudioAttr.bIsMultiChannel = pstAttr->stAudioAttr.bIsMultiChannel;
        if (pstAttr->stAudioAttr.eSampleRate < E_MI_HDMI_AUDIO_SAMPLERATE_MAX)
            pstDev->stAttr.stAudioAttr.eSampleRate = pstAttr->stAudioAttr.eSampleRate;
        if (pstAttr->stAudioAttr.eBitDepth < E_MI_HDMI_BIT_DEPTH_MAX)
            pstDev->stAttr.stAudioAttr.eBitDepth = pstAttr->stAudioAttr.eBitDepth;
        if (pstAttr->stAudioAttr.eCodeType < E_MI_HDMI_ACODE_MAX)
            pstDev->stAttr.stAudioAttr.eCodeType = pstAttr->stAudioAttr.eCodeType;
    }
    _MI_HDMI_ChkColorFormatForSpecTiming(pstDev);
    return MI_SUCCESS;
}

MI_S32 MI_HDMI_IMPL_GetAttr(MI_HDMI_DeviceId_e eHdmi, MI_HDMI_Attr_t *pstAttr)
{
    MI_BOOL bConnect = FALSE;
    MI_HDMI_Dev_t *pstDev = &_gstHdmiModule.astDev[0];
    MhalHdmitxSinkInfoConfig_t stSinkInfo;

    CHECK_INIT(1544);
    CHECK_DEVID(1545, eHdmi);
    CHECK_PTR(1546, pstAttr);
    stSinkInfo.enType = E_MHAL_HDMITX_SINK_INFO_HPD_STATUS;
    if (MhalHdmitxGetSinkInfo(pstDev->pHalCtx, &stSinkInfo) == E_MHAL_HDMITX_RET_SUCCESS)
        bConnect = stSinkInfo.stInfoUnit.stHpdStatus.bHpd;
    pstDev->stAttr.bConnect = bConnect;
    *pstAttr = pstDev->stAttr;
    return MI_SUCCESS;
}

MI_S32 MI_HDMI_IMPL_Start(MI_HDMI_DeviceId_e eHdmi)
{
    MI_HDMI_Dev_t *pstDev = &_gstHdmiModule.astDev[0];

    CHECK_INIT(1563);
    CHECK_DEVID(1564, eHdmi);
    DBG_INFO(1566, "\n");
    CHECK_OPEN(1570, pstDev);
    if (pstDev->bPowerOn == TRUE)
    {
        DBG_WRN(1576, "Dev[%d] is %s\n", eHdmi, "Already Started!");
        return MI_ERR_HDMI_DRV_FAILED;
    }
    _mi_Hdmi_SetAttrBegin(pstDev);
    _mi_Hdmi_SetAttr(pstDev);
    _mi_Hdmi_SetAttrEnd(pstDev);
    _mi_Hdmi_SetAvOnOff(pstDev, TRUE);
    _mi_Hdmi_SetSignalOnOff(pstDev, TRUE);
    CamOsMsSleep(200);
    _mi_Hdmi_SetAvMute(pstDev, FALSE);
    pstDev->bPowerOn = TRUE;
    return MI_SUCCESS;
}

MI_S32 MI_HDMI_IMPL_Stop(MI_HDMI_DeviceId_e eHdmi)
{
    MI_HDMI_Dev_t *pstDev = &_gstHdmiModule.astDev[0];

    CHECK_INIT(1596);
    CHECK_DEVID(1597, eHdmi);
    DBG_INFO(1599, "\n");
    CHECK_OPEN(1603, pstDev);
    if (pstDev->bPowerOn == FALSE)
    {
        DBG_WRN(1609, "Dev[%d] is %s\n", eHdmi, "Already Stoped!");
        return MI_SUCCESS;
    }
    if (pstDev->bPowerOn == TRUE)
    {
        _mi_Hdmi_SetAvMute(pstDev, TRUE);
        CamOsMsSleep(200);
        _mi_Hdmi_SetSignalOnOff(pstDev, FALSE);
        _mi_Hdmi_SetAttrBegin(pstDev);
        _mi_Hdmi_SetAvOnOff(pstDev, FALSE);
    }
    pstDev->bPowerOn = FALSE;
    return MI_SUCCESS;
}

MI_S32 MI_HDMI_IMPL_SetAvMute(MI_HDMI_DeviceId_e eHdmi, MI_BOOL bAvMute)
{
    MI_HDMI_Dev_t *pstDev = &_gstHdmiModule.astDev[0];

    CHECK_INIT(1636);
    CHECK_DEVID(1637, eHdmi);
    DBG_INFO(1639, "%s\n", bAvMute ? "Mute" : "UnMute");
    CHECK_OPEN(1643, pstDev);
    if (!pstDev->bPowerOn)
    {
        DBG_WRN(1649, "Module is NOT Started!\n");
        return MI_ERR_HDMI_NOT_INIT;
    }
    if (pstDev->stAttr.stVideoAttr.eOutputMode == E_MI_HDMI_OUTPUT_MODE_HDMI)
    {
        if (bAvMute)
        {
            _mi_Hdmi_SetAvMute(pstDev, TRUE);
            _mi_Hdmi_SetAvOnOff(pstDev, FALSE);
            if (bAvMute == TRUE)
                CamOsMsSleep(100);
        }
        else
        {
            _mi_Hdmi_SetAvOnOff(pstDev, TRUE);
            _mi_Hdmi_SetAvMute(pstDev, FALSE);
        }
    }
    else
    {
        _mi_Hdmi_SetAvOnOff(pstDev, !bAvMute);
    }
    return MI_SUCCESS;
}

MI_S32 MI_HDMI_IMPL_ForceGetEdid(MI_HDMI_DeviceId_e eHdmi, MI_HDMI_Edid_t *pstEdidData)
{
    MI_S32 s32Ret;
    MI_HDMI_Dev_t *pstDev = &_gstHdmiModule.astDev[0];

    CHECK_INIT(1680);
    CHECK_DEVID(1681, eHdmi);
    memset(pstEdidData, 0, sizeof(MI_HDMI_Edid_t));
    s32Ret = _mi_Hdmi_GetEdid(pstDev, 0, &pstEdidData->au8Edid[0]);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1685, "Failed To Get Edid(0) (0x%x)!\n", s32Ret);
        return MI_ERR_HDMI_DRV_FAILED;
    }
    pstEdidData->bEdidValid = TRUE;
    pstEdidData->u32Edidlength = MI_HDMI_EDID_BLOCK_SIZE;
    if (!pstEdidData->au8Edid[MI_HDMI_EDID_EXT_COUNT])
        return s32Ret;
    s32Ret = _mi_Hdmi_GetEdid(pstDev, 1, &pstEdidData->au8Edid[MI_HDMI_EDID_BLOCK_SIZE]);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1691, "Failed To Get Edid(1) (0x%x)!\n", s32Ret);
        return MI_ERR_HDMI_DRV_FAILED;
    }
    pstEdidData->u32Edidlength = 2 * MI_HDMI_EDID_BLOCK_SIZE;
    return s32Ret;
}

MI_S32 MI_HDMI_IMPL_SetInfoFrame(MI_HDMI_DeviceId_e eHdmi, MI_HDMI_InfoFrame_t *pstInfoFrame)
{
    MI_S32 s32Ret;
    MI_HDMI_Dev_t *pstDev = &_gstHdmiModule.astDev[0];
    MhalHdmitxInfoFrameConfig_t stFrameCfg;

    memset(&stFrameCfg, 0, sizeof(MhalHdmitxInfoFrameConfig_t));
    CHECK_INIT(1710);
    CHECK_DEVID(1711, eHdmi);
    CHECK_PTR(1712, pstInfoFrame);
    switch (pstInfoFrame->eInfoFrameType)
    {
        case E_MI_HDMI_INFOFRAME_TYPE_AVI:
        {
            MI_HDMI_AviInfoFrameVer_t *pstAvi = &pstDev->stAviInfoFrame;
            MhalHdmitxAviInfoFrameConfig_t *pstAviCfg = &stFrameCfg.stInfoFrame.stAviInfoFrame;

            stFrameCfg.bEn = TRUE;
            stFrameCfg.enType = E_MHAL_HDMITX_INFOFRAM_TYPE_AVI;
            *pstAvi = pstInfoFrame->unInforUnit.stAviInfoFrame;
            pstAviCfg->enScanInfo = (MhalHdmitxScanInfo_e)pstAvi->eScanInfo;
            pstAviCfg->A0Value = pstAvi->A0Value;
            pstAviCfg->enColorType = Get_MHAL_ColorFormat(pstAvi->eColorType);
            pstAviCfg->bEnableAfdOverWrite = pstAvi->bEnableAfdOverWrite;
            pstAviCfg->enAfdRatio = (MhalHdmitxVideoAfdRatio_e)pstAvi->eAfdRatio;
            pstAviCfg->enAspectRatio = (MhalHdmitxAspectRatio_e)pstAvi->eAspectRatio;
            pstAviCfg->enColorimetry = (MhalHdmitxColorimetry_e)pstAvi->eColorimetry;
            pstAviCfg->enExtColorimetry = (MhalHdmitxExtColorimetry_e)pstAvi->eExtColorimetry;
            pstAviCfg->enTimingType = Get_MHAL_Timing(pstAvi->eTimingType);
            pstAviCfg->enYccQuantRange = (MhalHdmitxYccQuantRange_e)pstAvi->eYccQuantRange;
            pstDev->stAttr.stEnInfoFrame.bEnableAviInfoFrame = TRUE;
            break;
        }
        case E_MI_HDMI_INFOFRAME_TYPE_SPD:
            stFrameCfg.bEn = TRUE;
            stFrameCfg.enType = E_MHAL_HDMITX_INFOFRAM_TYPE_SPD;
            pstDev->stSpdInfoFrame = pstInfoFrame->unInforUnit.stSpdInfoFrame;
            memcpy(stFrameCfg.stInfoFrame.stSpdInfoFrame.au8VendorName, pstDev->stSpdInfoFrame.au8VendorName, 8);
            memcpy(stFrameCfg.stInfoFrame.stSpdInfoFrame.au8ProductDescription, pstDev->stSpdInfoFrame.au8ProductDescription, 16);
            pstDev->stAttr.stEnInfoFrame.bEnableSpdInfoFrame = TRUE;
            break;
        case E_MI_HDMI_INFOFRAME_TYPE_AUDIO:
        {
            MI_HDMI_AudInfoFrameVer_t *pstAud = &pstDev->stAudInfoFrame;
            MhalHdmitxAudInfoFrameConfig_t *pstAudCfg = &stFrameCfg.stInfoFrame.stAudInfoFrame;

            stFrameCfg.bEn = TRUE;
            stFrameCfg.enType = E_MHAL_HDMITX_INFOFRAM_TYPE_AUDIO;
            *pstAud = pstInfoFrame->unInforUnit.stAudInfoFrame;
            pstAudCfg->u32ChannelCount = pstAud->u32ChannelCount;
            pstAudCfg->enAudioCodeType = pstAud->eAudioCodeType == E_MI_HDMI_ACODE_NON_PCM ? E_MHAL_HDMITX_AUDIO_CODE_NON_PCM
                                                                                          : E_MHAL_HDMITX_AUDIO_CODE_PCM;
            pstAudCfg->enSampleRate = (MhalHdmitxSampleRate_e)Get_MHAL_AUDIOSR(pstAud->eSampleRate);
            pstDev->stAttr.stEnInfoFrame.bEnableAudInfoFrame = TRUE;
            break;
        }
        default:
            DBG_ERR(1776, "Unsupported info frame type !!\n");
            return MI_ERR_HDMI_INVALID_PARAM;
    }
    s32Ret = MhalHdmitxSetInfoFrame(pstDev->pHalCtx, &stFrameCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1781, "Failed To Set InfoFrame, ret[0x%x]\n", s32Ret);
        return MI_ERR_HDMI_DRV_FAILED;
    }
    return s32Ret;
}

MI_S32 MI_HDMI_IMPL_GetInfoFrame(MI_HDMI_DeviceId_e eHdmi, MI_HDMI_InfoFrameType_e eInfoFrameType, MI_HDMI_InfoFrame_t *pstInfoFrame)
{
    MI_HDMI_Dev_t *pstDev = &_gstHdmiModule.astDev[0];

    CHECK_INIT(1793);
    CHECK_DEVID(1794, eHdmi);
    CHECK_PTR(1795, pstInfoFrame);
    memset(pstInfoFrame, 0, sizeof(MI_HDMI_InfoFrame_t));
    pstInfoFrame->eInfoFrameType = eInfoFrameType;
    switch (eInfoFrameType)
    {
        case E_MI_HDMI_INFOFRAME_TYPE_AVI:
            pstInfoFrame->unInforUnit.stAviInfoFrame = pstDev->stAviInfoFrame;
            break;
        case E_MI_HDMI_INFOFRAME_TYPE_SPD:
            pstInfoFrame->unInforUnit.stSpdInfoFrame = pstDev->stSpdInfoFrame;
            break;
        case E_MI_HDMI_INFOFRAME_TYPE_AUDIO:
            pstInfoFrame->unInforUnit.stAudInfoFrame = pstDev->stAudInfoFrame;
            break;
        default:
            DBG_ERR(1809, "Unsupported info frame type !!\n", eInfoFrameType);
            return MI_ERR_HDMI_INVALID_PARAM;
    }
    return MI_SUCCESS;
}
