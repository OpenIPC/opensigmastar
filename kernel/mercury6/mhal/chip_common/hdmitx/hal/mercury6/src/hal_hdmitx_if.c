#include "../../../../../include/common/mhal_common.h"
#include "../../pub/hdmitx_debug.h"
#include "../../pub/hal_hdmitx_st.h"
#include "../../../drv/hdmitx/inc/drv_hdmitx_ctx.h"
#include "../../../../../include/hdmitx/apiHDMITx.h"
#include "../../../drv/hdmitx/src/drv/hdmitx/include/drvHDMITx.h"
#include "cam_os_wrapper.h"
#include "../../../drv/hdmitx/inc/drv_hdmitx_os.h"

#define PRINT_NONE  "\33[m"
#define PRINT_RED   "\33[1;31m"

#define HDMITX_DBG_LEVEL_HAL_IF     0x00000020

#define HDMITX_MSG(dbglv, _fmt, _args...)                   \
    do                                                      \
        if (_gu32HdmitxDbgLevel & dbglv)                    \
        {                                                   \
            CamOsPrintf(_fmt, ##_args);                     \
        }                                                   \
    while (0)

#define HDMITX_ERR(_fmt, _args...)                          \
    do                                                      \
    {                                                       \
        CamOsPrintf(PRINT_RED _fmt PRINT_NONE, ##_args);    \
    } while (0)

#define PARSING_HAL_COLOR_FMT(x)        ( x == E_HAL_HDMITX_COLOR_RGB444 ? "RGB444" : \
                                          x == E_HAL_HDMITX_COLOR_YUV444 ? "YUV444" : \
                                          x == E_HAL_HDMITX_COLOR_YUV422 ? "YUV422" : \
                                          x == E_HAL_HDMITX_COLOR_YUV420 ? "YUV420" : \
                                          x == E_HAL_HDMITX_COLOR_AUTO   ? "AUTO"   : \
                                                                           "UNKNOWN" )

#define PARSING_HAL_OUTPUT_MODE(x)      ( x == E_HAL_HDMITX_OUTPUT_MODE_DVI       ?  "DVI"       : \
                                          x == E_HAL_HDMITX_OUTPUT_MODE_DVI_HDCP  ?  "DVI_HDCP"  : \
                                          x == E_HAL_HDMITX_OUTPUT_MODE_HDMI      ?  "HDMI"      : \
                                          x == E_HAL_HDMITX_OUTPUT_MODE_HDMI_HDCP ?  "HDMI_HDCP" : \
                                                                                     "UNKNOWN")

#define PARSING_HAL_COLOR_DEPTH(x)      ( x == E_HAL_HDMITX_CD_NO_ID    ? "NO_ID"   : \
                                          x == E_HAL_HDMITX_CD_24_BITS  ? "24 Bits" : \
                                          x == E_HAL_HDMITX_CD_30_BITS  ? "30 Bits" : \
                                          x == E_HAL_HDMITX_CD_36_BITS  ? "36 Bits" : \
                                          x == E_HAL_HDMITX_CD_48_BITS  ? "48 Bits" : \
                                                                          "UNKNOWN" )

#define PARSING_HAL_TIMING(x)           ( x == E_HAL_HDMITX_RES_720X480P_60HZ   ? "720x480p60"      : \
                                          x == E_HAL_HDMITX_RES_720X576P_50HZ   ? "720x576p50"      : \
                                          x == E_HAL_HDMITX_RES_1280X720P_60HZ  ? "1280x720p60"     : \
                                          x == E_HAL_HDMITX_RES_1280X720P_50HZ  ? "1280x720p50"     : \
                                          x == E_HAL_HDMITX_RES_1920X1080P_24HZ ? "1920x1080p24"    : \
                                          x == E_HAL_HDMITX_RES_1920X1080P_25HZ ? "1920x1080p25"    : \
                                          x == E_HAL_HDMITX_RES_1920X1080P_30HZ ? "1920x1080p30"    : \
                                          x == E_HAL_HDMITX_RES_1920X1080P_50HZ ? "1920x1080p50"    : \
                                          x == E_HAL_HDMITX_RES_1920X1080P_60HZ ? "1920x1080p60"    : \
                                          x == E_HAL_HDMITX_RES_3840X2160P_24HZ ? "3840x2160p24"    : \
                                          x == E_HAL_HDMITX_RES_3840X2160P_25HZ ? "3840x2160p25"    : \
                                          x == E_HAL_HDMITX_RES_3840X2160P_30HZ ? "3840x2160p30"    : \
                                          x == E_HAL_HDMITX_RES_3840X2160P_50HZ ? "3840x2160p50"    : \
                                          x == E_HAL_HDMITX_RES_3840X2160P_60HZ ? "3840x2160p60"    : \
                                          x == E_HAL_HDMITX_RES_1024X768P_60HZ  ? "1024x768p60"     : \
                                          x == E_HAL_HDMITX_RES_1366X768P_60HZ  ? "1366x768p60"     : \
                                          x == E_HAL_HDMITX_RES_1440X900P_60HZ  ? "1440x900p60"     : \
                                          x == E_HAL_HDMITX_RES_1280X800P_60HZ  ? "1280x800p60"     : \
                                          x == E_HAL_HDMITX_RES_1280X1024P_60HZ ? "1280x1024p60"    : \
                                          x == E_HAL_HDMITX_RES_1680X1050P_60HZ ? "1680x1050p60"    : \
                                          x == E_HAL_HDMITX_RES_1600X1200P_60HZ ? "1600x1200p60"    : \
                                          x == E_HAL_HDMITX_RES_1920X1200P_60HZ ? "1920x1200p60"    : \
                                          x == E_HAL_HDMITX_RES_2560X1440P_30HZ ? "2560x1440p30"    : \
                                          x == E_HAL_HDMITX_RES_1280X720P_2997HZ ? "1280x720p2997"   : \
                                          x == E_HAL_HDMITX_RES_1280X720P_5994HZ ? "1280x720p5994"   : \
                                          x == E_HAL_HDMITX_RES_1920X1080P_2997HZ ? "1920x1080p2997"  : \
                                          x == E_HAL_HDMITX_RES_1920X1080P_5994HZ ? "1920x1080p5994"  : \
                                          x == E_HAL_HDMITX_RES_2560X1440P_50HZ ? "2560x1440p50"    : \
                                          x == E_HAL_HDMITX_RES_2560X1440P_60HZ ? "2560x1440p60"    : \
                                          x == E_HAL_HDMITX_RES_3840X2160P_2997HZ ? "3840x2160p2997"  : \
                                          x == E_HAL_HDMITX_RES_1920X1080P_2398HZ ? "1920x1080p2398"  : \
                                          x == E_HAL_HDMITX_RES_800X600P_60HZ  ? "800x600p60"      : \
                                                                                  "UNKNOWN" )

#define PARSING_HAL_AUDIO_FREQ(x)       ( x == E_HAL_HDMITX_AUDIO_FREQ_NO_SIG ? "NO_SIG"    : \
                                          x == E_HAL_HDMITX_AUDIO_FREQ_32K    ? "32K"       : \
                                          x == E_HAL_HDMITX_AUDIO_FREQ_44K    ? "44K"       : \
                                          x == E_HAL_HDMITX_AUDIO_FREQ_48K    ? "48K"       : \
                                          x == E_HAL_HDMITX_AUDIO_FREQ_88K    ? "88K"       : \
                                          x == E_HAL_HDMITX_AUDIO_FREQ_96K    ? "96K"       : \
                                          x == E_HAL_HDMITX_AUDIO_FREQ_176K   ? "176K"      : \
                                          x == E_HAL_HDMITX_AUDIO_FREQ_192K   ? "192K"      : \
                                                                               "UNKNOWN" )

#define PARSING_HAL_AUDIO_CH(x)         ( x == E_HAL_HDMITX_AUDIO_CH_2 ? "CH_2" : \
                                          x == E_HAL_HDMITX_AUDIO_CH_8 ? "CH_8" : \
                                                                         "UNKNOWN" )

#define PARSING_HAL_AUDIO_CODING(x)     ( x == E_HAL_HDMITX_AUDIO_CODING_PCM    ? "PCM"     : \
                                          x == E_HAL_HDMITX_AUDIO_CODING_NONPCM ? "NONPCM"  : \
                                                                                  "UNKNOWN" )

#define PARSING_HAL_AUDIO_FMT(x)        ( x == E_HAL_HDMITX_AUDIO_FORMAT_PCM ? "PCM"    : \
                                          x == E_HAL_HDMITX_AUDIO_FORMAT_DSD ? "DSD"    : \
                                          x == E_HAL_HDMITX_AUDIO_FORMAT_HBR ? "HBR"    : \
                                          x == E_HAL_HDMITX_AUDIO_FORMAT_NA  ? "NA"     : \
                                                                               "UNKNOWN" )

#define PARSING_HAL_SINK_TYPE(x)        ( x == E_HAL_HDMITX_SINK_INFO_EDID_DATA    ?  "EDID_DATA" : \
                                          x == E_HAL_HDMITX_SINK_INFO_HPD_STATUS   ?  "HPD_STATUS" : \
                                          x == E_HAL_HDMITX_SINK_INFO_COLOR_FORMAT ?  "COLOR_FORMAT" : \
                                          x == E_HAL_HDMITX_SINK_INFO_HDMI_SUPPORT ?  "HDMI_SUPPORT" : \
                                                                                      "UNKNOWN" )

#define PARSING_HAL_INFOFRAME_TYPE(x)   ( x == E_HAL_HDMITX_INFOFRAM_TYPE_AVI   ? "AVI" : \
                                          x == E_HAL_HDMITX_INFOFRAM_TYPE_SPD   ? "AVI" : \
                                          x == E_HAL_HDMITX_INFOFRAM_TYPE_AUDIO ? "AUDIO" : \
                                                                                  "UNKNOWN" )

#define HAL_HDMITX_CLK_NUM                      1

#define HAL_HDMITX_IF_SPD_INFOFRAME_DATA_SIZE   25
#define HAL_HDMITX_IF_AVI_INFOFRAME_DATA_SIZE   13
#define HAL_HDMITX_IF_AUD_INFOFRAME_DATA_SIZE   24

#ifndef TRUE
#define TRUE 1
#endif

#ifndef FALSE
#define FALSE 0
#endif

MS_BOOL MApi_HDMITx_Init(void);
MS_BOOL MApi_HDMITx_Exit(void);
void MApi_HDMITx_TurnOnOff(MS_BOOL state);
void MApi_HDMITx_SetHDMITxMode(HDMITX_OUTPUT_MODE mode);
void MApi_HDMITx_SetHDMITxMode_CD(HDMITX_OUTPUT_MODE mode, HDMITX_VIDEO_COLORDEPTH_VAL val);
void MApi_HDMITx_SetTMDSOnOff(MS_BOOL state);
void MApi_HDMITx_DisableTMDSCtrl(MS_BOOL bFlag);
void MApi_HDMITx_Exhibit(void);
MS_BOOL MApi_HDMITx_GetRxStatus(void);
MS_BOOL MApi_HDMITx_EdidChecking(void);
MS_BOOL MApi_HDMITx_GetEDIDData(MS_U8 *pEdidData, MS_BOOL BlockIdx);
MS_BOOL MApi_HDMITx_GetColorFormatFromEDID(HDMITX_VIDEO_TIMING timing, HDMITX_EDID_COLOR_FORMAT *pColorFmt);
MS_BOOL MApi_HDMITx_EDID_HDMISupport(MS_BOOL *HDMI_Support);
void MApi_HDMITx_SetVideoOnOff(MS_BOOL state);
void MApi_HDMITx_SetColorFormat(HDMITX_VIDEO_COLOR_FORMAT in_color, HDMITX_VIDEO_COLOR_FORMAT out_color);
void MApi_HDMITx_SetVideoOutputTiming(HDMITX_VIDEO_TIMING mode);
MS_BOOL MApi_HDMITx_ForceHDMIOutputColorFormat(MS_BOOL bflag, HDMITX_VIDEO_COLOR_FORMAT output);
void MApi_HDMITx_SetAudioOnOff(MS_BOOL state);
void MApi_HDMITx_SetAudioFrequency(HDMITX_AUDIO_FREQUENCY freq);
void MApi_HDMITx_SetAudioConfiguration(HDMITX_AUDIO_FREQUENCY freq, HDMITX_AUDIO_CHANNEL_COUNT ch, HDMITX_AUDIO_CODING_TYPE type);
void MApi_HDMITx_SetAudioSourceFormat(HDMITX_AUDIO_SOURCE_FORMAT fmt);
void MApi_HDMITx_DisableAvMuteCtrl(MS_BOOL bFlag);
void MApi_HDMITx_SetAVMUTE(MS_BOOL bflag);
void MApi_HDMITx_SetHDCPOnOff(MS_BOOL state);
void MApi_HDMITx_UnHDCPRxControl(HDMITX_UNHDCPRX_CONTROL state);
void MApi_HDMITx_HDCPRxFailControl(HDMITX_HDCPRXFail_CONTROL state);
void MApi_HDMITx_HDCP_StartAuth(MS_BOOL bFlag);
HDMITX_FSM_STATUS MApi_HDMITx_GetFsmStatus(void);
void MApi_HDMITx_PKT_User_Define(HDMITX_PACKET_TYPE packet_type, MS_BOOL def_flag, HDMITX_PACKET_PROCESS def_process, MS_U8 def_fcnt);
MS_BOOL MApi_HDMITx_PKT_Content_Define(HDMITX_PACKET_TYPE packet_type, MS_U8 *data, MS_U8 length);
void MApi_HDMITX_SetAnalogDrvCur(HDMITX_ANALOG_DRV_CUR_CONFIG *pstDrvCur);
MS_BOOL MApi_HDMITx_SetDbgLevel(MS_U16 u16DbgSwitch);
void MApi_HDMITx_SetHPDGpioPin(MS_U8 u8pin);

typedef struct
{
    HalHdmitxQueryRet_e (*pGetInfoFunc) (void *, void *);
    void (*pSetFunc) (void * , void *);
    u16  u16CfgSize;
}HalHdmitxQueryCallBackFunc_t;

bool gbHalIfInit = 0;
HalHdmitxQueryCallBackFunc_t gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_MAX];

HDMITX_VIDEO_COLOR_FORMAT __HalHdmitxIfTransColorFmt(HalHdmitxColorType_e enColor)
{
    HDMITX_VIDEO_COLOR_FORMAT enColorFmt;

    enColorFmt = enColor == E_HAL_HDMITX_COLOR_YUV444 ? HDMITX_VIDEO_COLOR_YUV444 :
                 enColor == E_HAL_HDMITX_COLOR_YUV422 ? HDMITX_VIDEO_COLOR_YUV422 :
                 enColor == E_HAL_HDMITX_COLOR_YUV420 ? HDMITX_VIDEO_COLOR_YUV420 :
                                                        HDMITX_VIDEO_COLOR_RGB444 ;
    return enColorFmt;
}

HalHdmitxColorType_e __HalHdmitxIfTransColorFmtToHal(HDMITX_VIDEO_COLOR_FORMAT enColorFmt)
{
    HalHdmitxColorType_e enColor;

    enColor = enColorFmt == HDMITX_VIDEO_COLOR_YUV444 ? E_HAL_HDMITX_COLOR_YUV444 :
              enColorFmt == HDMITX_VIDEO_COLOR_YUV422 ? E_HAL_HDMITX_COLOR_YUV422 :
              enColorFmt == HDMITX_VIDEO_COLOR_YUV420 ? E_HAL_HDMITX_COLOR_YUV420 :
                                                        E_HAL_HDMITX_COLOR_RGB444;
    return enColor;
}

HDMITX_VIDEO_COLORDEPTH_VAL __HalHdmitxIfTransColorDepth(HalHdmitxColorDepthType_e enColorDepth)
{
    HDMITX_VIDEO_COLORDEPTH_VAL enCD;

    enCD = enColorDepth == E_HAL_HDMITX_CD_24_BITS ? HDMITX_VIDEO_CD_24Bits :
           enColorDepth == E_HAL_HDMITX_CD_30_BITS ? HDMITX_VIDEO_CD_30Bits :
           enColorDepth == E_HAL_HDMITX_CD_36_BITS ? HDMITX_VIDEO_CD_36Bits :
           enColorDepth == E_HAL_HDMITX_CD_48_BITS ? HDMITX_VIDEO_CD_48Bits :
                                                     HDMITX_VIDEO_CD_NoID;
    return enCD;
}

HDMITX_OUTPUT_MODE __HalHdmitxIfTransOutputMode(HalHdmitxOutpuModeType_e enOutputMode)
{
    HDMITX_OUTPUT_MODE enMode;

    enMode = enOutputMode == E_HAL_HDMITX_OUTPUT_MODE_HDMI      ? HDMITX_HDMI      :
             enOutputMode == E_HAL_HDMITX_OUTPUT_MODE_HDMI_HDCP ? HDMITX_HDMI_HDCP :
             enOutputMode == E_HAL_HDMITX_OUTPUT_MODE_DVI_HDCP  ? HDMITX_DVI_HDCP  :
                                                                  HDMITX_DVI;
    return enMode;
}

HDMITX_VIDEO_TIMING __HalHdmitxIfTransTimingRes(HalHdmitxTimingResType_e enTiming)
{
    HDMITX_VIDEO_TIMING enVideoTiming;

    enVideoTiming = enTiming == E_HAL_HDMITX_RES_720X480P_60HZ   ? HDMITX_RES_720x480p :
                    enTiming == E_HAL_HDMITX_RES_720X576P_50HZ   ? HDMITX_RES_720x576p :
                    enTiming == E_HAL_HDMITX_RES_1280X720P_60HZ  ? HDMITX_RES_1280x720p_60Hz :
                    enTiming == E_HAL_HDMITX_RES_1280X720P_50HZ  ? HDMITX_RES_1280x720p_50Hz :
                    enTiming == E_HAL_HDMITX_RES_1920X1080P_24HZ ? HDMITX_RES_1920x1080p_24Hz :
                    enTiming == E_HAL_HDMITX_RES_1920X1080P_25HZ ? HDMITX_RES_1920x1080p_25Hz :
                    enTiming == E_HAL_HDMITX_RES_1920X1080P_30HZ ? HDMITX_RES_1920x1080p_30Hz :
                    enTiming == E_HAL_HDMITX_RES_1920X1080P_50HZ ? HDMITX_RES_1920x1080p_50Hz :
                    enTiming == E_HAL_HDMITX_RES_1920X1080P_60HZ ? HDMITX_RES_1920x1080p_60Hz :
                    enTiming == E_HAL_HDMITX_RES_3840X2160P_24HZ ? HDMITX_RES_3840x2160p_24Hz :
                    enTiming == E_HAL_HDMITX_RES_3840X2160P_25HZ ? HDMITX_RES_3840x2160p_25Hz :
                    enTiming == E_HAL_HDMITX_RES_3840X2160P_30HZ ? HDMITX_RES_3840x2160p_30Hz :
                    enTiming == E_HAL_HDMITX_RES_3840X2160P_50HZ ? HDMITX_RES_3840x2160p_50Hz :
                    enTiming == E_HAL_HDMITX_RES_3840X2160P_60HZ ? HDMITX_RES_3840x2160p_60Hz :
                    enTiming == E_HAL_HDMITX_RES_1024X768P_60HZ  ? HDMITX_RES_1024x768p_60Hz :
                    enTiming == E_HAL_HDMITX_RES_1366X768P_60HZ  ? HDMITX_RES_1366x768p_60Hz :
                    enTiming == E_HAL_HDMITX_RES_1440X900P_60HZ  ? HDMITX_RES_1440x900p_60Hz :
                    enTiming == E_HAL_HDMITX_RES_1280X800P_60HZ  ? HDMITX_RES_1280x800p_60Hz :
                    enTiming == E_HAL_HDMITX_RES_1280X1024P_60HZ ? HDMITX_RES_1280x1024p_60Hz :
                    enTiming == E_HAL_HDMITX_RES_1680X1050P_60HZ ? HDMITX_RES_1680x1050p_60Hz :
                    enTiming == E_HAL_HDMITX_RES_1600X1200P_60HZ ? HDMITX_RES_1600x1200p_60Hz :
                    enTiming == E_HAL_HDMITX_RES_2560X1440P_30HZ ? HDMITX_RES_2560x1440p_30Hz :
                    enTiming == E_HAL_HDMITX_RES_1920X1200P_60HZ ? HDMITX_RES_1920x1200p_60Hz :
                    enTiming == E_HAL_HDMITX_RES_1920X1080P_2997HZ ? HDMITX_RES_1920x1080p_2997Hz :
                    enTiming == E_HAL_HDMITX_RES_1920X1080P_5994HZ ? HDMITX_RES_1920x1080p_5994Hz :
                    enTiming == E_HAL_HDMITX_RES_1280X720P_5994HZ ? HDMITX_RES_1280x720p_5994Hz :
                    enTiming == E_HAL_HDMITX_RES_1280X720P_2997HZ ? HDMITX_RES_1280x720p_2997Hz :
                    enTiming == E_HAL_HDMITX_RES_2560X1440P_50HZ ? HDMITX_RES_2560x1440p_50Hz :
                    enTiming == E_HAL_HDMITX_RES_2560X1440P_60HZ ? HDMITX_RES_2560x1440p_60Hz :
                    enTiming == E_HAL_HDMITX_RES_3840X2160P_2997HZ ? HDMITX_RES_3840x2160p_2997Hz :
                    enTiming == E_HAL_HDMITX_RES_1920X1080P_2398HZ ? HDMITX_RES_1920x1080p_2398Hz :
                    enTiming == E_HAL_HDMITX_RES_800X600P_60HZ   ? HDMITX_RES_800x600p_60Hz :
                                                                   HDMITX_RES_MAX;
    return enVideoTiming;
}

HDMITX_AUDIO_FREQUENCY __HalHdmitxIfTransAudioFreq(HalHdmitxAudioFreqType_e enAudioFreq)
{
    HDMITX_AUDIO_FREQUENCY enFreq;

    enFreq = enAudioFreq == E_HAL_HDMITX_AUDIO_FREQ_NO_SIG  ? HDMITX_AUDIO_FREQ_NO_SIG :
             enAudioFreq == E_HAL_HDMITX_AUDIO_FREQ_32K     ? HDMITX_AUDIO_32K :
             enAudioFreq == E_HAL_HDMITX_AUDIO_FREQ_44K     ? HDMITX_AUDIO_44K :
             enAudioFreq == E_HAL_HDMITX_AUDIO_FREQ_48K     ? HDMITX_AUDIO_48K :
             enAudioFreq == E_HAL_HDMITX_AUDIO_FREQ_88K     ? HDMITX_AUDIO_88K :
             enAudioFreq == E_HAL_HDMITX_AUDIO_FREQ_96K     ? HDMITX_AUDIO_96K :
             enAudioFreq == E_HAL_HDMITX_AUDIO_FREQ_176K    ? HDMITX_AUDIO_176K :
             enAudioFreq == E_HAL_HDMITX_AUDIO_FREQ_192K    ? HDMITX_AUDIO_192K :
                                                              HDMITX_AUDIO_FREQ_MAX_NUM;
    return enFreq;
}

HDMITX_AUDIO_SOURCE_FORMAT __HalHdmitxIfTransAudioSrcFmt(HalHdmitxAudioSourceFormat_e enSrcFmt)
{
    HDMITX_AUDIO_SOURCE_FORMAT enFmt;

    enFmt = enSrcFmt == E_HAL_HDMITX_AUDIO_FORMAT_PCM ? HDMITX_AUDIO_FORMAT_PCM :
            enSrcFmt == E_HAL_HDMITX_AUDIO_FORMAT_DSD ? HDMITX_AUDIO_FORMAT_DSD :
            enSrcFmt == E_HAL_HDMITX_AUDIO_FORMAT_HBR ? HDMITX_AUDIO_FORMAT_HBR :
                                                        HDMITX_AUDIO_FORMAT_NA;
    return enFmt;
}

HDMITX_AUDIO_CHANNEL_COUNT __HalHdmitxIfTransAudioCh(HalHdmitxAudioChannelType_e enAudioCh)
{
    HDMITX_AUDIO_CHANNEL_COUNT enCh;

    enCh = enAudioCh == E_HAL_HDMITX_AUDIO_CH_2 ? HDMITX_AUDIO_CH_2 :
                                                  HDMITX_AUDIO_CH_8;
    return enCh;
}

HDMITX_AUDIO_CODING_TYPE __HalHdmitxIfTransAudioCoding(HalHdmitxAudioCodingType_e enAudioCoding)
{
    HDMITX_AUDIO_CODING_TYPE enCode;

    enCode = enAudioCoding == E_HAL_HDMITX_AUDIO_CODING_PCM ? HDMITX_AUDIO_PCM :
                                                              HDMITX_AUDIO_NONPCM;

    return enCode;
}

bool __HalHdmitxIfCheckEdidRdy(void)
{
    bool bEdidChk = 1;
    u32 u32Time = DrvHdmitxOsGetSystemTime();
    while(1)
    {
        DrvHdmitxOsMsSleep(10);
        bEdidChk = MApi_HDMITx_EdidChecking();

        if( bEdidChk || (DrvHdmitxOsGetSystemTime() - u32Time) > 200)
        {
            break;
        }
    }

    return bEdidChk;
}

HalHdmitxQueryRet_e _HalHdmitxIfGetInfoClkSet(void *pCtx, void *pCfg)
{
    HalHdmitxQueryRet_e enRet = E_HAL_HDMITX_QUERY_RET_OK;
    HalHdmitxClkConfig_t *pstHalClkCfg = (HalHdmitxClkConfig_t *)pCfg;

    if(pstHalClkCfg->u32Num != HAL_HDMITX_CLK_NUM)
    {
        enRet = E_HAL_HDMITX_QUERY_RET_CFGERR;
        HDMITX_ERR("%s %d, Clk Num is not Correct, %d != %d\n",
            __FUNCTION__, 216, pstHalClkCfg->u32Num, HAL_HDMITX_CLK_NUM);
    }
    return enRet;
}

void _HalHdmitxIfSetClkSet(void *pCtx, void *pCfg)
{
    HalHdmitxClkConfig_t *pstHalClkCfg = (HalHdmitxClkConfig_t *)pCfg;
    MS_BOOL abEn[HAL_HDMITX_CLK_NUM];
    MS_U32  au32ClkRate[HAL_HDMITX_CLK_NUM];

    memcpy(abEn, pstHalClkCfg->bEn, sizeof(bool)*pstHalClkCfg->u32Num);
    memcpy(au32ClkRate, pstHalClkCfg->u32Rate, sizeof(u32)*pstHalClkCfg->u32Num);

    MDrv_HDMITx_SetClk(NULL, abEn, au32ClkRate, pstHalClkCfg->u32Num);
}

HalHdmitxQueryRet_e _HalHdmitxIfGetInfoClkGet(void *pCtx, void *pCfg)
{
    HalHdmitxQueryRet_e enRet = E_HAL_HDMITX_QUERY_RET_OK;
    HalHdmitxClkConfig_t *pstHalClkCfg = (HalHdmitxClkConfig_t *)pCfg;
    MS_BOOL abEn[HAL_HDMITX_CLK_NUM];
    MS_U32  au32ClkRate[HAL_HDMITX_CLK_NUM];

    if(pstHalClkCfg->u32Num == HAL_HDMITX_CLK_NUM)
    {
        if(MDrv_HDMITx_GetClk(NULL, abEn, au32ClkRate, HAL_HDMITX_CLK_NUM))
        {
            memcpy(pstHalClkCfg->bEn, abEn, sizeof(bool)*HAL_HDMITX_CLK_NUM);
            memcpy(pstHalClkCfg->u32Rate, au32ClkRate, sizeof(u32)*HAL_HDMITX_CLK_NUM);
        }
        else
        {
            enRet = E_HAL_HDMITX_QUERY_RET_CFGERR;
            HDMITX_ERR("%s %d, Get CLK Fail\n", __FUNCTION__, 251);
        }
    }
    else
    {
        enRet = E_HAL_HDMITX_QUERY_RET_CFGERR;
        HDMITX_ERR("%s %d, Clk Num is not Correct, %d != %d\n",
            __FUNCTION__, 257, pstHalClkCfg->u32Num, HAL_HDMITX_CLK_NUM);
    }
    return enRet;
}

void _HalHdmitxIfSetClkGet(void *pCtx, void *pCfg)
{
}

HalHdmitxQueryRet_e _HalHdmitxIfGetInfoInitConfig(void *pCtx, void *pCfg)
{
    HalHdmitxQueryRet_e enRet = E_HAL_HDMITX_QUERY_RET_OK;
    DrvHdmitxCtxConfig_t *pstHdmitxCtx = (DrvHdmitxCtxConfig_t *)pCtx;
    DrvHdmitxCtxHalContain_t *pstHalCtx = pstHdmitxCtx->pstHalCtx;

    pstHalCtx->bInit = 1;
    pstHalCtx->bVideoOnOff = 0;
    pstHalCtx->bAudioOnOff = 0;
    pstHalCtx->bSignal = 0;
    pstHalCtx->bAvMute = 1;

    HDMITX_MSG(HDMITX_DBG_LEVEL_HAL_IF, "%s %d, Init:%d, Video:%d, Audio:%d, AvMute:%d, Singal:%d\n",
        __FUNCTION__, 280,
        pstHalCtx->bInit, pstHalCtx->bVideoOnOff,
        pstHalCtx->bAudioOnOff, pstHalCtx->bAvMute,
        pstHalCtx->bSignal);

    return enRet;
}

void _HalHdmitxIfSetInitConfig(void *pCtx, void *pCfg)
{
    DrvHdmitxCtxConfig_t *pstHdmitxCtx = (DrvHdmitxCtxConfig_t *)pCtx;
    DrvHdmitxCtxHalContain_t *pstHalCtx = pstHdmitxCtx->pstHalCtx;

    MApi_HDMITx_Init();
    MApi_HDMITx_UnHDCPRxControl(E_UNHDCPRX_BLUE_SCREEN);
    MApi_HDMITx_HDCPRxFailControl(E_UNHDCPRX_BLUE_SCREEN);
    MApi_HDMITx_SetHDCPOnOff(FALSE);
    MApi_HDMITx_HDCP_StartAuth(FALSE);

    MApi_HDMITx_SetVideoOnOff(pstHalCtx->bVideoOnOff);
    MApi_HDMITx_SetAudioOnOff(pstHalCtx->bAudioOnOff);
    MApi_HDMITx_SetTMDSOnOff(pstHalCtx->bSignal);
    MApi_HDMITx_SetAVMUTE(pstHalCtx->bAvMute);
}

HalHdmitxQueryRet_e _HalHdmitxIfGetInfoDeInitConfig(void *pCtx, void *pCfg)
{
    HalHdmitxQueryRet_e enRet = E_HAL_HDMITX_QUERY_RET_OK;
    DrvHdmitxCtxConfig_t *pstHdmitxCtx = (DrvHdmitxCtxConfig_t *)pCtx;

    pstHdmitxCtx->pstHalCtx->bInit = 0;

    HDMITX_MSG(HDMITX_DBG_LEVEL_HAL_IF, "%s %d, Init:%d\n",
        __FUNCTION__, 316,
        pstHdmitxCtx->pstHalCtx->bInit);

    return enRet;
}

void _HalHdmitxIfSetDeInitConfig(void *pCtx, void *pCfg)
{
    MApi_HDMITx_Exit();
}

HalHdmitxQueryRet_e _HalHdmitxIfGetInfoAttrBeginConfig(void *pCtx, void *pCfg)
{
    HalHdmitxQueryRet_e enRet = E_HAL_HDMITX_QUERY_RET_OK;
    DrvHdmitxCtxConfig_t *pstHdmitxCtx = (DrvHdmitxCtxConfig_t *)pCtx;
    DrvHdmitxCtxHalContain_t *pstHalCtx = pstHdmitxCtx->pstHalCtx;

    HDMITX_MSG(HDMITX_DBG_LEVEL_HAL_IF, "%s %d, Attr Begin, %x\n",
        __FUNCTION__, 337, pstHalCtx->enStatusFlag);

    pstHalCtx->enStatusFlag |= E_HAL_HDMITX_STATUS_FLAG_ATTR_BEGIN;
    pstHalCtx->enStatusFlag &= ~E_HAL_HDMITX_STATUS_FLAG_ATTR_END;

    HDMITX_MSG(HDMITX_DBG_LEVEL_HAL_IF, "%s %d, Attr Begin, %x\n",
        __FUNCTION__, 343, pstHalCtx->enStatusFlag);
    return enRet;
}

void _HalHdmitxIfSetAttrBeingConfig(void *pCtx, void *pCfg)
{
    MApi_HDMITx_TurnOnOff(0);
}

HalHdmitxQueryRet_e _HalHdmitxIfGetInfoAttrConfig(void *pCtx, void *pCfg)
{
    HalHdmitxQueryRet_e enRet = E_HAL_HDMITX_QUERY_RET_OK;
    DrvHdmitxCtxConfig_t *pstHdmitxCtx = (DrvHdmitxCtxConfig_t *)pCtx;
    DrvHdmitxCtxHalContain_t *pstHalCtx = pstHdmitxCtx->pstHalCtx;
    HalHdmitxAttrConfig_t *pstAttrCfg = (HalHdmitxAttrConfig_t *)pCfg;

    memcpy(&pstHalCtx->stAttrCfg, pstAttrCfg, sizeof(HalHdmitxAttrConfig_t));

    HDMITX_MSG(HDMITX_DBG_LEVEL_HAL_IF, "%s %d, Video(%d, %s %s %s %s %s), Audio(%d, %s %s %s %s)\n",
        __FUNCTION__, 365,
        pstHalCtx->stAttrCfg.bVideoEn,
        PARSING_HAL_OUTPUT_MODE(pstHalCtx->stAttrCfg.enOutputMode),
        PARSING_HAL_COLOR_DEPTH(pstHalCtx->stAttrCfg.enColorDepth),
        PARSING_HAL_COLOR_FMT(pstHalCtx->stAttrCfg.enInColor),
        PARSING_HAL_COLOR_FMT(pstHalCtx->stAttrCfg.enOutColor),
        PARSING_HAL_TIMING(pstHalCtx->stAttrCfg.enTiming),
        pstHalCtx->stAttrCfg.bAudioEn,
        PARSING_HAL_AUDIO_FREQ(pstHalCtx->stAttrCfg.enAudioFreq),
        PARSING_HAL_AUDIO_CH(pstHalCtx->stAttrCfg.enAudioCh),
        PARSING_HAL_AUDIO_CODING(pstHalCtx->stAttrCfg.enAudioCode),
        PARSING_HAL_AUDIO_FMT(pstHalCtx->stAttrCfg.enAudioFmt));
    return enRet;
}

void _HalHdmitxIfSetAttrConfig(void *pCtx, void *pCfg)
{
    HalHdmitxAttrConfig_t *pstAttrCfg = (HalHdmitxAttrConfig_t *)pCfg;
    HDMITX_AUDIO_FREQUENCY enAudioFreq;
    HDMITX_AUDIO_SOURCE_FORMAT enAudioFmt;
    HDMITX_AUDIO_CODING_TYPE enAudioCode;
    HDMITX_AUDIO_CHANNEL_COUNT enAudioCh;

    HDMITX_VIDEO_COLOR_FORMAT enInColor, enOutColor;
    HDMITX_VIDEO_COLORDEPTH_VAL enColorDepth;
    HDMITX_OUTPUT_MODE enOutputMode;
    HDMITX_VIDEO_TIMING enTiming;

    if(pstAttrCfg->bAudioEn)
    {
        enAudioFreq = __HalHdmitxIfTransAudioFreq(pstAttrCfg->enAudioFreq);
        enAudioFmt  = __HalHdmitxIfTransAudioSrcFmt(pstAttrCfg->enAudioFmt);
        enAudioCode = __HalHdmitxIfTransAudioCoding(pstAttrCfg->enAudioCode);
        enAudioCh   = __HalHdmitxIfTransAudioCh(pstAttrCfg->enAudioCh);
        MApi_HDMITx_SetAudioConfiguration(enAudioFreq, enAudioCh, enAudioCode);
        MApi_HDMITx_SetAudioSourceFormat(enAudioFmt);
        MApi_HDMITx_SetAudioFrequency(enAudioFreq);
    }

    if(pstAttrCfg->bVideoEn)
    {
        enOutputMode = __HalHdmitxIfTransOutputMode(pstAttrCfg->enOutputMode);
        enInColor    = __HalHdmitxIfTransColorFmt(pstAttrCfg->enInColor);
        enOutColor   = __HalHdmitxIfTransColorFmt(pstAttrCfg->enOutColor);
        enColorDepth = __HalHdmitxIfTransColorDepth(pstAttrCfg->enColorDepth);
        enTiming     = __HalHdmitxIfTransTimingRes(pstAttrCfg->enTiming);

        MApi_HDMITx_SetHDMITxMode(enOutputMode);
        MApi_HDMITx_SetColorFormat(enInColor, enOutColor);
        MApi_HDMITx_ForceHDMIOutputColorFormat( (pstAttrCfg->enOutColor == E_HAL_HDMITX_COLOR_AUTO) ? 0 : 1, enOutColor);
        MApi_HDMITx_SetHDMITxMode_CD(enOutputMode, enColorDepth);
        MApi_HDMITx_SetVideoOutputTiming(enTiming);
    }
}

HalHdmitxQueryRet_e _HalHdmitxIfGetInfoAttrEndConfig(void *pCtx, void *pCfg)
{
    HalHdmitxQueryRet_e enRet = E_HAL_HDMITX_QUERY_RET_OK;
    DrvHdmitxCtxConfig_t *pstHdmitxCtx = (DrvHdmitxCtxConfig_t *)pCtx;
    DrvHdmitxCtxHalContain_t *pstHalCtx = pstHdmitxCtx->pstHalCtx;

    HDMITX_MSG(HDMITX_DBG_LEVEL_HAL_IF, "%s %d, Attr End, %x\n", __FUNCTION__, 431, pstHalCtx->enStatusFlag);

    if(pstHalCtx->enStatusFlag & E_HAL_HDMITX_STATUS_FLAG_ATTR_BEGIN)
    {
        pstHalCtx->enStatusFlag |= E_HAL_HDMITX_STATUS_FLAG_ATTR_END;
        pstHalCtx->enStatusFlag &= ~E_HAL_HDMITX_STATUS_FLAG_ATTR_BEGIN;
    }
    else
    {
        enRet = E_HAL_HDMITX_QUERY_RET_ERR;
        pstHalCtx->enStatusFlag |= E_HAL_HDMITX_STATUS_FLAG_ATTR_END;
        HDMITX_ERR("%s %d, No Begin\n", __FUNCTION__, 442);
    }

    HDMITX_MSG(HDMITX_DBG_LEVEL_HAL_IF, "%s %d, Attr End, %x\n", __FUNCTION__, 445, pstHalCtx->enStatusFlag);

    return enRet;
}

void _HalHdmitxIfSetAttrEndConfig(void *pCtx, void *pCfg)
{
    HDMITX_FSM_STATUS enStatus;
    MS_U32 u32Time1, u32Time2;

    MApi_HDMITx_TurnOnOff(1);

    MApi_HDMITx_Exhibit();

    u32Time1 = DrvHdmitxOsGetSystemTime();

    while(1)
    {
        DrvHdmitxOsMsSleep(10);

        enStatus = MApi_HDMITx_GetFsmStatus();
        u32Time2 = DrvHdmitxOsGetSystemTime();

        if(enStatus == E_HDMITX_FSM_STATUS_DONE || (u32Time2 - u32Time1) > 500)
        {
            break;
        }
    }

    HDMITX_MSG(HDMITX_DBG_LEVEL_HAL_IF, "%s %d, Status:%d, Time:%d\n",
        __FUNCTION__, 475, enStatus, (u32Time2 - u32Time1));
}

HalHdmitxQueryRet_e _HalHdmitxIfGetInfoSignalConfig(void *pCtx, void *pCfg)
{
    HalHdmitxQueryRet_e enRet = E_HAL_HDMITX_QUERY_RET_OK;
    DrvHdmitxCtxConfig_t *pstHdmitxCtx = (DrvHdmitxCtxConfig_t *)pCtx;
    DrvHdmitxCtxHalContain_t *pstHalCtx = pstHdmitxCtx->pstHalCtx;
    HalHdmitxSignalConfig_t *pstSignalCfg = (HalHdmitxSignalConfig_t *)pCfg;

    pstHalCtx->bSignal = pstSignalCfg->bEn;

    HDMITX_MSG(HDMITX_DBG_LEVEL_HAL_IF, "%s %d, Signal=%d\n",
        __FUNCTION__, 491,
        pstHalCtx->bSignal);

    return enRet;
}

void _HalHdmitxIfSetSignalConfig(void *pCtx, void *pCfg)
{
    HalHdmitxSignalConfig_t *pstSignalCfg = (HalHdmitxSignalConfig_t *)pCfg;

    if(pstSignalCfg->bEn)
    {
        MApi_HDMITx_DisableTMDSCtrl(0);
        MApi_HDMITx_SetTMDSOnOff(1);
    }
    else
    {
        MApi_HDMITx_SetTMDSOnOff(0);
        MApi_HDMITx_DisableTMDSCtrl(1);
    }
}

HalHdmitxQueryRet_e _HalHdmitxIfGetInfoMuteConfig(void *pCtx, void *pCfg)
{
    HalHdmitxQueryRet_e enRet = E_HAL_HDMITX_QUERY_RET_OK;
    DrvHdmitxCtxConfig_t *pstHdmitxCtx = (DrvHdmitxCtxConfig_t *)pCtx;
    DrvHdmitxCtxHalContain_t *pstHalCtx = pstHdmitxCtx->pstHalCtx;
    HalHdmitxMuteConfig_t *pstMuteCfg = (HalHdmitxMuteConfig_t *)pCfg;

    HDMITX_MSG(HDMITX_DBG_LEVEL_HAL_IF, "%s %d, Vidoe:%d, Audio:%d, AvMute:%d\n",
        __FUNCTION__, 524,
        pstHalCtx->bVideoOnOff, pstHalCtx->bAudioOnOff, pstHalCtx->bAvMute);

    if(pstMuteCfg->enType & E_HAL_HDMITX_MUTE_VIDEO)
    {
        pstHalCtx->bVideoOnOff = pstMuteCfg->bMute ? 0 : 1;
    }

    if(pstMuteCfg->enType & E_HAL_HDMITX_MUTE_AUDIO)
    {
        pstHalCtx->bAudioOnOff = pstMuteCfg->bMute ? 0 : 1;
    }

    if(pstMuteCfg->enType & E_HAL_HDMITX_MUTE_AVMUTE)
    {
        pstHalCtx->bAvMute = pstMuteCfg->bMute;
    }

    HDMITX_MSG(HDMITX_DBG_LEVEL_HAL_IF, "%s %d, enType:%x, Vidoe:%d, Audio:%d, AvMute:%d\n",
        __FUNCTION__, 543,
        pstMuteCfg->enType,  pstHalCtx->bVideoOnOff,
        pstHalCtx->bAudioOnOff,  pstHalCtx->bAvMute);

    return enRet;
}

void _HalHdmitxIfSetMuteConfig(void *pCtx, void *pCfg)
{
    HalHdmitxMuteConfig_t *pstMuteCfg = (HalHdmitxMuteConfig_t *)pCfg;

    if(pstMuteCfg->bMute)
    {
        if(pstMuteCfg->enType & E_HAL_HDMITX_MUTE_AVMUTE)
        {
            MApi_HDMITx_SetAVMUTE(1);
            MApi_HDMITx_DisableAvMuteCtrl(1);
        }

        if(pstMuteCfg->enType & E_HAL_HDMITX_MUTE_VIDEO)
        {
            MApi_HDMITx_SetVideoOnOff(0);
        }

        if(pstMuteCfg->enType & E_HAL_HDMITX_MUTE_AUDIO)
        {
            MApi_HDMITx_SetAudioOnOff(0);
        }
    }
    else
    {
        if(pstMuteCfg->enType & E_HAL_HDMITX_MUTE_AUDIO)
        {
            MApi_HDMITx_SetAudioOnOff(1);
        }

        if(pstMuteCfg->enType & E_HAL_HDMITX_MUTE_VIDEO)
        {
            MApi_HDMITx_SetVideoOnOff(1);
        }

        if(pstMuteCfg->enType & E_HAL_HDMITX_MUTE_AVMUTE)
        {
            MApi_HDMITx_DisableAvMuteCtrl(0);
            MApi_HDMITx_SetAVMUTE(0);
        }
    }
}

HalHdmitxQueryRet_e _HalHdmitxIfGetInfoAnalogDrvCurConfig(void *pCtx, void *pCfg)
{
    HalHdmitxQueryRet_e enRet = E_HAL_HDMITX_QUERY_RET_OK;
    DrvHdmitxCtxConfig_t *pstHdmitxCtxCfg = (DrvHdmitxCtxConfig_t *)pCtx;
    HalHdmitxAnaloDrvCurConfig_t *pstAnalgDrvCurCfg = (HalHdmitxAnaloDrvCurConfig_t *)pCfg;

    memcpy(&pstHdmitxCtxCfg->pstHalCtx->stAnalogDrvCurCfg, pstAnalgDrvCurCfg, sizeof(HalHdmitxAnaloDrvCurConfig_t));
    HDMITX_MSG(HDMITX_DBG_LEVEL_HAL_IF, "%s %d, (%x %x %x %x), (%x %x %x %x) (%x %x %x)\n",
        __FUNCTION__, 604,
        pstHdmitxCtxCfg->pstHalCtx->stAnalogDrvCurCfg.u8DrvCurTap1Ch0,
        pstHdmitxCtxCfg->pstHalCtx->stAnalogDrvCurCfg.u8DrvCurTap1Ch1,
        pstHdmitxCtxCfg->pstHalCtx->stAnalogDrvCurCfg.u8DrvCurTap1Ch2,
        pstHdmitxCtxCfg->pstHalCtx->stAnalogDrvCurCfg.u8DrvCurTap1Ch3,
        pstHdmitxCtxCfg->pstHalCtx->stAnalogDrvCurCfg.u8DrvCurTap2Ch0,
        pstHdmitxCtxCfg->pstHalCtx->stAnalogDrvCurCfg.u8DrvCurTap2Ch1,
        pstHdmitxCtxCfg->pstHalCtx->stAnalogDrvCurCfg.u8DrvCurTap2Ch2,
        pstHdmitxCtxCfg->pstHalCtx->stAnalogDrvCurCfg.u8DrvCurTap2Ch3,
        pstHdmitxCtxCfg->pstHalCtx->stAnalogDrvCurCfg.u8DrvCurPdRtermCh,
        pstHdmitxCtxCfg->pstHalCtx->stAnalogDrvCurCfg.u8DrvCurPdLdoPreDrvCh,
        pstHdmitxCtxCfg->pstHalCtx->stAnalogDrvCurCfg.u8DrvCurPdLdoMuxCh);

    return enRet;
}

void _HalHdmitxIfSetAnalogDrvCurConfig(void *pCtx, void *pCfg)
{
    HalHdmitxAnaloDrvCurConfig_t *pstAnalgDrvCurCfg = (HalHdmitxAnaloDrvCurConfig_t *)pCfg;
    HDMITX_ANALOG_DRV_CUR_CONFIG stAnalogCfg;

    stAnalogCfg.u8DrvCurTap1Ch0 = pstAnalgDrvCurCfg->u8DrvCurTap1Ch0;
    stAnalogCfg.u8DrvCurTap1Ch1 = pstAnalgDrvCurCfg->u8DrvCurTap1Ch1;
    stAnalogCfg.u8DrvCurTap1Ch2 = pstAnalgDrvCurCfg->u8DrvCurTap1Ch2;
    stAnalogCfg.u8DrvCurTap1Ch3 = pstAnalgDrvCurCfg->u8DrvCurTap1Ch3;

    stAnalogCfg.u8DrvCurTap2Ch0 = pstAnalgDrvCurCfg->u8DrvCurTap2Ch0;
    stAnalogCfg.u8DrvCurTap2Ch1 = pstAnalgDrvCurCfg->u8DrvCurTap2Ch1;
    stAnalogCfg.u8DrvCurTap2Ch2 = pstAnalgDrvCurCfg->u8DrvCurTap2Ch2;
    stAnalogCfg.u8DrvCurTap2Ch3 = pstAnalgDrvCurCfg->u8DrvCurTap2Ch3;

    stAnalogCfg.u8DrvCurPdRtermCh = pstAnalgDrvCurCfg->u8DrvCurPdRtermCh;
    stAnalogCfg.u8DrvCurPdLdoPreDrvCh = pstAnalgDrvCurCfg->u8DrvCurPdLdoPreDrvCh;
    stAnalogCfg.u8DrvCurPdLdoMuxCh = pstAnalgDrvCurCfg->u8DrvCurPdLdoMuxCh;

    MApi_HDMITX_SetAnalogDrvCur(&stAnalogCfg);
}

HalHdmitxQueryRet_e _HalHdmitxIfGetInfoSinkInfoConfig(void *pCtx, void *pCfg)
{
    HalHdmitxQueryRet_e enRet = E_HAL_HDMITX_QUERY_RET_OK;
    HalHdmitxSinkInfoConfig_t *pstHalSinkInfCfg = (HalHdmitxSinkInfoConfig_t *)pCfg;

    HDMITX_MSG(HDMITX_DBG_LEVEL_HAL_IF, "%s %d, enType: %s\n",
        __FUNCTION__, 651, PARSING_HAL_SINK_TYPE(pstHalSinkInfCfg->enType));

    switch(pstHalSinkInfCfg->enType)
    {
        case E_HAL_HDMITX_SINK_INFO_EDID_DATA:
        {
            HalHdmitxSinkEdidDataConfig_t *pstEdidData = &pstHalSinkInfCfg->stInfoUnit.stEdidData;

            if(MApi_HDMITx_GetEDIDData(pstEdidData->au8EdidData, pstEdidData->u8BlockId) == 0)
            {
                if( __HalHdmitxIfCheckEdidRdy())
                {
                    if(MApi_HDMITx_GetEDIDData(pstEdidData->au8EdidData, pstEdidData->u8BlockId) == 0)
                    {
                        enRet = E_HAL_HDMITX_QUERY_RET_ERR;
                        HDMITX_ERR("%s %d, Get Edid Data Fail\n", __FUNCTION__, 667);
                    }
                }
                else
                {
                    enRet = E_HAL_HDMITX_QUERY_RET_ERR;
                    HDMITX_ERR("%s %d, Check Edid Data Fail\n", __FUNCTION__, 673);
                }
            }
            break;
        }

        case E_HAL_HDMITX_SINK_INFO_COLOR_FORMAT:
        {
            HalHdmitxSinkColorFormatConfig_t *pstSinkColorCfg = &pstHalSinkInfCfg->stInfoUnit.stColoFmt;
            HDMITX_VIDEO_TIMING timing = __HalHdmitxIfTransTimingRes(pstSinkColorCfg->enTiming);
            HDMITX_EDID_COLOR_FORMAT eColorFmt = 0;

            if(MApi_HDMITx_GetColorFormatFromEDID(timing, &eColorFmt) == 0)
            {
                if( __HalHdmitxIfCheckEdidRdy())
                {
                    if(MApi_HDMITx_GetColorFormatFromEDID(timing, &eColorFmt) == 0)
                    {
                        enRet = E_HAL_HDMITX_QUERY_RET_ERR;
                        HDMITX_ERR("%s %d, Get Color FmtFail\n", __FUNCTION__, 692);
                    }
                }
                else
                {
                    enRet = E_HAL_HDMITX_QUERY_RET_ERR;
                    HDMITX_ERR("%s %d, Check Edid Data Fail\n", __FUNCTION__, 698);
                }
            }

            if(enRet == E_HAL_HDMITX_QUERY_RET_OK)
            {
                pstSinkColorCfg->enColor = 0;

                if(eColorFmt & ( 1<< HDMITX_EDID_Color_RGB_444))
                {
                    pstSinkColorCfg->enColor |= E_HAL_HDMITX_COLOR_RGB444;
                }

                if(eColorFmt & ( 1<< HDMITX_EDID_Color_YCbCr_444))
                {
                    pstSinkColorCfg->enColor |= E_HAL_HDMITX_COLOR_YUV444;
                }

                if(eColorFmt & ( 1<< HDMITX_EDID_Color_YCbCr_422))
                {
                    pstSinkColorCfg->enColor |= E_HAL_HDMITX_COLOR_YUV422;
                }

                if(eColorFmt & ( 1<< HDMITX_EDID_Color_YCbCr_420))
                {
                    pstSinkColorCfg->enColor |=  E_HAL_HDMITX_COLOR_YUV420;
                }
            }
            break;
        }

        case E_HAL_HDMITX_SINK_INFO_HDMI_SUPPORT:
        {
            HalHdmitxSinkSupportHdmiConfig_t *pstHdmiSupportedCfg = &pstHalSinkInfCfg->stInfoUnit.stSupportedHdmi;
            MS_BOOL  bHdmiSupport = 0;

            if(MApi_HDMITx_EDID_HDMISupport(&bHdmiSupport) == 0)
            {
                if( __HalHdmitxIfCheckEdidRdy())
                {
                    if(MApi_HDMITx_EDID_HDMISupport(&bHdmiSupport) == 0)
                    {
                        enRet = E_HAL_HDMITX_QUERY_RET_ERR;
                        HDMITX_ERR("%s %d, Get HDMI Supported Fail\n", __FUNCTION__, 741);
                    }
                }
                else
                {
                    enRet = E_HAL_HDMITX_QUERY_RET_ERR;
                    HDMITX_ERR("%s %d, Check Edid Data Fail\n", __FUNCTION__, 747);
                }
            }

            if(enRet == E_HAL_HDMITX_QUERY_RET_OK)
            {
                pstHdmiSupportedCfg->bSupported = bHdmiSupport;
            }
            break;
        }

        case E_HAL_HDMITX_SINK_INFO_HPD_STATUS:
            pstHalSinkInfCfg->stInfoUnit.stHpdStatus.bHpd = MApi_HDMITx_GetRxStatus();
            break;

        default:
            enRet = E_HAL_HDMITX_QUERY_RET_CFGERR;
            HDMITX_ERR("%s %d, Unkonw Type %d\n", __FUNCTION__, 764, pstHalSinkInfCfg->enType);
            break;
    }

    return enRet;
}

void _HalHdmitxIfSetSinkInfoConfig(void *pCtx, void *pCfg)
{
}

HalHdmitxQueryRet_e _HalHdmitxIfGetInfoInfoFrameConfig(void *pCtx, void *pCfg)
{
    HalHdmitxQueryRet_e enRet = E_HAL_HDMITX_QUERY_RET_OK;
    HalHdmitxInfoFrameConfig_t *pstInfoFrameCfg = (HalHdmitxInfoFrameConfig_t *)pCfg;

    HDMITX_MSG(HDMITX_DBG_LEVEL_HAL_IF, "%s %d, enType:%s, En:%d\n",
        __FUNCTION__, 784,
        PARSING_HAL_INFOFRAME_TYPE(pstInfoFrameCfg->enType),
        pstInfoFrameCfg->bEn);

    if(pstInfoFrameCfg->enType == E_HAL_HDMITX_INFOFRAM_TYPE_MAX)
    {
        enRet = E_HAL_HDMITX_QUERY_RET_CFGERR;
        HDMITX_ERR("%s %d, enType is Unknown %d", __FUNCTION__, 792, pstInfoFrameCfg->enType);
    }
    else
    {
        u8 u8DataLen;

        u8DataLen = pstInfoFrameCfg->enType == E_HAL_HDMITX_INFOFRAM_TYPE_AVI   ? HAL_HDMITX_IF_AVI_INFOFRAME_DATA_SIZE :
                    pstInfoFrameCfg->enType == E_HAL_HDMITX_INFOFRAM_TYPE_SPD   ? HAL_HDMITX_IF_SPD_INFOFRAME_DATA_SIZE :
                    pstInfoFrameCfg->enType == E_HAL_HDMITX_INFOFRAM_TYPE_AUDIO ? HAL_HDMITX_IF_AUD_INFOFRAME_DATA_SIZE :
                                                                                  0;

        if(pstInfoFrameCfg->u8DataLen > u8DataLen)
        {
            enRet = E_HAL_HDMITX_QUERY_RET_CFGERR;
            HDMITX_ERR("%s %d, %s InfoFrame Data Len is not mathc %d != %d",
                __FUNCTION__, 806,
                PARSING_HAL_INFOFRAME_TYPE(pstInfoFrameCfg->enType),
                pstInfoFrameCfg->u8DataLen, u8DataLen);
        }
    }
    return enRet;
}

void _HalHdmitxIfSetInfoFrameConfig(void *pCtx, void *pCfg)
{
    HalHdmitxInfoFrameConfig_t *pstInfoFrameCfg = (HalHdmitxInfoFrameConfig_t *)pCfg;
    HDMITX_PACKET_TYPE enPacketTyep;

    enPacketTyep = pstInfoFrameCfg->enType == E_HAL_HDMITX_INFOFRAM_TYPE_AVI ? HDMITX_AVI_INFOFRAME :
                   pstInfoFrameCfg->enType == E_HAL_HDMITX_INFOFRAM_TYPE_SPD ? HDMITX_SPD_INFOFRAME :
                                                                               HDMITX_AUDIO_INFOFRAME;
    if(pstInfoFrameCfg->bEn)
    {
        if(MApi_HDMITx_PKT_Content_Define(enPacketTyep, pstInfoFrameCfg->au8Data, pstInfoFrameCfg->u8DataLen) == 0)
        {
            HDMITX_ERR("%s %d, Set %s Info Fail\n",
                __FUNCTION__, 827, PARSING_HAL_INFOFRAME_TYPE(pstInfoFrameCfg->enType));
        }
        else
        {
            MApi_HDMITx_PKT_User_Define(enPacketTyep, 1, HDMITX_CYCLIC_PACKET, 1);
        }
    }
    else
    {
        MApi_HDMITx_PKT_User_Define(enPacketTyep, 0, HDMITX_CYCLIC_PACKET, 1);
    }
}

HalHdmitxQueryRet_e _HalHdmitxIfGetInfoDebugLevelConfig(void *pCtx, void *pCfg)
{
    HalHdmitxQueryRet_e enRet = E_HAL_HDMITX_QUERY_RET_OK;

    return enRet;
}

void _HalHdmitxIfSetDebugLevelConfig(void *pCtx, void *pCfg)
{
    u32 *pu32DebugLevel = (u32 *)pCfg;
    u16 u16DbgLevel;

    HDMITX_MSG(HDMITX_DBG_LEVEL_HAL_IF, "%s %d, DbgLevel:%x\n", __FUNCTION__, 857, *pu32DebugLevel);
    u16DbgLevel = *pu32DebugLevel & 0xFFFF;
    MApi_HDMITx_SetDbgLevel(u16DbgLevel);
}

HalHdmitxQueryRet_e _HalHdmitxIfGetHpdConfig(void *pCtx, void *pCfg)
{
    DrvHdmitxCtxConfig_t *pstHdmitxCtx = (DrvHdmitxCtxConfig_t *)pCtx;
    HalHdmitxHpdConfig_t *pstHpdCfg = (HalHdmitxHpdConfig_t *)pCfg;
    HalHdmitxQueryRet_e enRet = E_HAL_HDMITX_QUERY_RET_OK;

    memcpy(&pstHdmitxCtx->pstHalCtx->stHpdCfg, pstHpdCfg, sizeof(HalHdmitxHpdConfig_t));

    HDMITX_MSG(HDMITX_DBG_LEVEL_HAL_IF, "%s %d, Hpd GpioNum=%d\n",
        __FUNCTION__, 873,
        pstHdmitxCtx->pstHalCtx->stHpdCfg.u8GpioNum);
    return enRet;
}

void _HalHdmitxIfSetHpdConfig(void *pCtx, void *pCfg)
{
    HalHdmitxHpdConfig_t *pstHpdCfg = (HalHdmitxHpdConfig_t *)pCfg;

    MApi_HDMITx_SetHPDGpioPin(pstHpdCfg->u8GpioNum);
}

bool _HalHdmitxIfGetCallBack(DrvHdmitxCtxConfig_t *pstHdmitxCfg, HalHdmitxQueryConfig_t *pstQueryCfg)
{
    memset(&pstQueryCfg->stOutCfg, 0, sizeof(HalHdmitxQueryOutConfig_t));

    if(pstQueryCfg->stInCfg.u32CfgSize != gpHdmitxCbTbl[pstQueryCfg->stInCfg.enQueryType].u16CfgSize)
    {
        pstQueryCfg->stOutCfg.enQueryRet = E_HAL_HDMITX_QUERY_RET_CFGERR;
        HDMITX_ERR("%s %d, Size %d != %d\n",
            __FUNCTION__, 896,
            pstQueryCfg->stInCfg.u32CfgSize,
            gpHdmitxCbTbl[pstQueryCfg->stInCfg.enQueryType].u16CfgSize);
    }
    else
    {
        pstQueryCfg->stOutCfg.pSetFunc = gpHdmitxCbTbl[pstQueryCfg->stInCfg.enQueryType].pSetFunc;

        if(pstQueryCfg->stOutCfg.pSetFunc == NULL)
        {
            pstQueryCfg->stOutCfg.enQueryRet = E_HAL_HDMITX_QUERY_RET_NOTSUPPORT;
        }
        else
        {
            pstQueryCfg->stOutCfg.enQueryRet =
                gpHdmitxCbTbl[pstQueryCfg->stInCfg.enQueryType].pGetInfoFunc(pstHdmitxCfg, pstQueryCfg->stInCfg.pInCfg);
        }
    }

    return 1;
}

bool HalHdmitxIfInit(void)
{
    if(gbHalIfInit)
    {
        return 1;
    }

    memset(gpHdmitxCbTbl, 0, sizeof(HalHdmitxQueryCallBackFunc_t)* E_HAL_HDMITX_QUERY_MAX);
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_INIT].pSetFunc     = _HalHdmitxIfSetInitConfig;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_INIT].pGetInfoFunc = _HalHdmitxIfGetInfoInitConfig;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_INIT].u16CfgSize   = 0;

    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_DEINIT].pSetFunc     = _HalHdmitxIfSetDeInitConfig;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_DEINIT].pGetInfoFunc = _HalHdmitxIfGetInfoDeInitConfig;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_DEINIT].u16CfgSize   = 0;

    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_ATTR_BEGIN].pSetFunc     = _HalHdmitxIfSetAttrBeingConfig;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_ATTR_BEGIN].pGetInfoFunc = _HalHdmitxIfGetInfoAttrBeginConfig;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_ATTR_BEGIN].u16CfgSize   = 0;

    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_ATTR].pSetFunc     = _HalHdmitxIfSetAttrConfig;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_ATTR].pGetInfoFunc = _HalHdmitxIfGetInfoAttrConfig;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_ATTR].u16CfgSize   =  sizeof(HalHdmitxAttrConfig_t);

    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_ATTR_END].pSetFunc     = _HalHdmitxIfSetAttrEndConfig;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_ATTR_END].pGetInfoFunc = _HalHdmitxIfGetInfoAttrEndConfig;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_ATTR_END].u16CfgSize   =  0;

    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_SIGNAL].pSetFunc     = _HalHdmitxIfSetSignalConfig;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_SIGNAL].pGetInfoFunc = _HalHdmitxIfGetInfoSignalConfig;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_SIGNAL].u16CfgSize   =  sizeof(HalHdmitxSignalConfig_t);

    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_MUTE].pSetFunc     = _HalHdmitxIfSetMuteConfig;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_MUTE].pGetInfoFunc = _HalHdmitxIfGetInfoMuteConfig;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_MUTE].u16CfgSize   =  sizeof(HalHdmitxMuteConfig_t);

    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_ANALOG_DRV_CUR].pSetFunc     = _HalHdmitxIfSetAnalogDrvCurConfig;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_ANALOG_DRV_CUR].pGetInfoFunc = _HalHdmitxIfGetInfoAnalogDrvCurConfig;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_ANALOG_DRV_CUR].u16CfgSize   =  sizeof(HalHdmitxAnaloDrvCurConfig_t);

    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_SINK_INFO].pSetFunc     = _HalHdmitxIfSetSinkInfoConfig;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_SINK_INFO].pGetInfoFunc = _HalHdmitxIfGetInfoSinkInfoConfig;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_SINK_INFO].u16CfgSize   =  sizeof(HalHdmitxSinkInfoConfig_t);

    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_INFO_FRAME].pSetFunc     = _HalHdmitxIfSetInfoFrameConfig;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_INFO_FRAME].pGetInfoFunc = _HalHdmitxIfGetInfoInfoFrameConfig;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_INFO_FRAME].u16CfgSize   =  sizeof(HalHdmitxInfoFrameConfig_t);

    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_DEBUG_LEVEL].pSetFunc     = _HalHdmitxIfSetDebugLevelConfig;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_DEBUG_LEVEL].pGetInfoFunc = _HalHdmitxIfGetInfoDebugLevelConfig;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_DEBUG_LEVEL].u16CfgSize   =  sizeof(u32);

    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_HPD].pSetFunc     = _HalHdmitxIfSetHpdConfig;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_HPD].pGetInfoFunc = _HalHdmitxIfGetHpdConfig;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_HPD].u16CfgSize   =  sizeof(HalHdmitxHpdConfig_t);

    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_CLK_SET].pSetFunc     = _HalHdmitxIfSetClkSet;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_CLK_SET].pGetInfoFunc = _HalHdmitxIfGetInfoClkSet;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_CLK_SET].u16CfgSize   =  sizeof(HalHdmitxClkConfig_t);

    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_CLK_GET].pSetFunc     = _HalHdmitxIfSetClkGet;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_CLK_GET].pGetInfoFunc = _HalHdmitxIfGetInfoClkGet;
    gpHdmitxCbTbl[E_HAL_HDMITX_QUERY_CLK_GET].u16CfgSize   =  sizeof(HalHdmitxClkConfig_t);

    gbHalIfInit = 1;
    return 1;
}

bool HalHdmitxIfDeInit(void)
{
    if(gbHalIfInit == 0)
    {
        HDMITX_ERR("%s %d, HalIf not init\n", __FUNCTION__, 996);
        return 0;
    }
    gbHalIfInit = 0;
    memset(gpHdmitxCbTbl, 0, sizeof(HalHdmitxQueryCallBackFunc_t)* E_HAL_HDMITX_QUERY_MAX);

    return 1;
}

bool HalHdmitxIfQuery(void *pCtx,  void *pCfg)
{
    bool bRet = 1;

    if(pCtx == NULL || pCfg == NULL)
    {
        HDMITX_ERR("%s %d, Input Param is Empty\n", __FUNCTION__, 1011);
        bRet = 0;
    }
    else
    {
        bRet = _HalHdmitxIfGetCallBack((DrvHdmitxCtxConfig_t *)pCtx, (HalHdmitxQueryConfig_t *)pCfg);
    }

    return bRet;
}
