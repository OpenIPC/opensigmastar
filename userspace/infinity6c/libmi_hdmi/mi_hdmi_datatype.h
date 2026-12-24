#ifndef _MI_HDMI_DATATYPE_H_
#define _MI_HDMI_DATATYPE_H_

#include "mi_common_datatype.h"

#define MI_ERR_HDMI_INVALID_PARAM MI_DEF_ERR(E_MI_MODULE_ID_HDMI, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_ILLEGAL_PARAM)
#define MI_ERR_HDMI_DRV_FAILED MI_DEF_ERR(E_MI_MODULE_ID_HDMI, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_FAILED)
#define MI_ERR_HDMI_EDID_HEADER_ERR MI_DEF_ERR(E_MI_MODULE_ID_HDMI, E_MI_ERR_LEVEL_ERROR, E_MI_HDMI_ERR_EDID_HEADER_ERR)
#define MI_ERR_HDMI_EDID_DATA_ERR MI_DEF_ERR(E_MI_MODULE_ID_HDMI, E_MI_ERR_LEVEL_ERROR, E_MI_HDMI_ERR_EDID_DATA_ERR)
#define MI_ERR_HDMI_EDID_PRASE_ERR MI_DEF_ERR(E_MI_MODULE_ID_HDMI, E_MI_ERR_LEVEL_ERROR, E_MI_HDMI_ERR_EDID_PRASE_ERR)

typedef enum
{
    E_MI_HDMI_ERR_UNSUPPORT_TIMING = 480,
    E_MI_HDMI_ERR_UNSUPPORT_COLORTYPE,
    E_MI_HDMI_ERR_UNSUPPORT_COLORDEPTH,
    E_MI_HDMI_ERR_UNSUPPORT_OUTPUTMODE,
    E_MI_HDMI_ERR_UNSUPPORT_ACODETYPE,
    E_MI_HDMI_ERR_UNSUPPORT_AFREQ,
    E_MI_HDMI_ERR_EDID_HEADER_ERR,
    E_MI_HDMI_ERR_EDID_DATA_ERR,
    E_MI_HDMI_ERR_EDID_PRASE_ERR,
    E_MI_HDMI_ERR_MAX,
} MI_HDMI_ErrCode_e;

typedef enum
{
    E_MI_HDMI_ID_0,
    E_MI_HDMI_ID_MAX,
} MI_HDMI_DeviceId_e;

typedef enum
{
    E_MI_HDMI_EVENT_HOTPLUG,
    E_MI_HDMI_EVENT_NO_PLUG,
    E_MI_HDMI_EVENT_MAX,
} MI_HDMI_EventType_e;

typedef enum
{
    E_MI_HDMI_TIMING_480_60I,
    E_MI_HDMI_TIMING_480_60P,
    E_MI_HDMI_TIMING_576_50I,
    E_MI_HDMI_TIMING_576_50P,
    E_MI_HDMI_TIMING_720_50P,
    E_MI_HDMI_TIMING_720_60P,
    E_MI_HDMI_TIMING_1080_50I,
    E_MI_HDMI_TIMING_1080_50P,
    E_MI_HDMI_TIMING_1080_60I,
    E_MI_HDMI_TIMING_1080_60P,
    E_MI_HDMI_TIMING_1080_30P,
    E_MI_HDMI_TIMING_1080_25P,
    E_MI_HDMI_TIMING_1080_24P,
    E_MI_HDMI_TIMING_4K2K_30P,
    E_MI_HDMI_TIMING_1440_50P,
    E_MI_HDMI_TIMING_1440_60P,
    E_MI_HDMI_TIMING_1440_24P,
    E_MI_HDMI_TIMING_1440_30P,
    E_MI_HDMI_TIMING_1470_50P,
    E_MI_HDMI_TIMING_1470_60P,
    E_MI_HDMI_TIMING_1470_24P,
    E_MI_HDMI_TIMING_1470_30P,
    E_MI_HDMI_TIMING_1920x2205_24P,
    E_MI_HDMI_TIMING_1920x2205_30P,
    E_MI_HDMI_TIMING_4K2K_25P,
    E_MI_HDMI_TIMING_4K1K_60P,
    E_MI_HDMI_TIMING_4K2K_60P,
    E_MI_HDMI_TIMING_4K2K_24P,
    E_MI_HDMI_TIMING_4K2K_50P,
    E_MI_HDMI_TIMING_2205_24P,
    E_MI_HDMI_TIMING_4K1K_120P,
    E_MI_HDMI_TIMING_4096x2160_24P,
    E_MI_HDMI_TIMING_4096x2160_25P,
    E_MI_HDMI_TIMING_4096x2160_30P,
    E_MI_HDMI_TIMING_4096x2160_50P,
    E_MI_HDMI_TIMING_4096x2160_60P,
    E_MI_HDMI_TIMING_1024x768_60P,
    E_MI_HDMI_TIMING_1280x1024_60P,
    E_MI_HDMI_TIMING_1440x900_60P,
    E_MI_HDMI_TIMING_1600x1200_60P,
    E_MI_HDMI_TIMING_1280x800_60P,
    E_MI_HDMI_TIMING_1366x768_60P,
    E_MI_HDMI_TIMING_1680x1050_60P,
    E_MI_HDMI_TIMING_1920x1080_5994P,
    E_MI_HDMI_TIMING_1920x1080_2997P,
    E_MI_HDMI_TIMING_1280x720_5994P,
    E_MI_HDMI_TIMING_1280x720_2997P,
    E_MI_HDMI_TIMING_3840x2160_2997P,
    E_MI_HDMI_TIMING_800x600_60P,
    E_MI_HDMI_TIMING_MAX,
} MI_HDMI_TimingType_e;

typedef enum
{
    E_MI_HDMI_COLOR_TYPE_RGB444,
    E_MI_HDMI_COLOR_TYPE_YCBCR422,
    E_MI_HDMI_COLOR_TYPE_YCBCR444,
    E_MI_HDMI_COLOR_TYPE_YCBCR420,
    E_MI_HDMI_COLOR_TYPE_MAX,
} MI_HDMI_ColorType_e;

typedef enum
{
    E_MI_HDMI_OUTPUT_MODE_HDMI,
    E_MI_HDMI_OUTPUT_MODE_HDMI_HDCP,
    E_MI_HDMI_OUTPUT_MODE_DVI,
    E_MI_HDMI_OUTPUT_MODE_DVI_HDCP,
    E_MI_HDMI_OUTPUT_MODE_MAX,
} MI_HDMI_OutputMode_e;

typedef enum
{
    E_MI_HDMI_DEEP_COLOR_24BIT,
    E_MI_HDMI_DEEP_COLOR_30BIT,
    E_MI_HDMI_DEEP_COLOR_36BIT,
    E_MI_HDMI_DEEP_COLOR_48BIT,
    E_MI_HDMI_DEEP_COLOR_MAX,
} MI_HDMI_DeepColor_e;

typedef enum
{
    E_MI_HDMI_AUDIO_SAMPLERATE_UNKNOWN,
    E_MI_HDMI_AUDIO_SAMPLERATE_32K,
    E_MI_HDMI_AUDIO_SAMPLERATE_44K,
    E_MI_HDMI_AUDIO_SAMPLERATE_48K,
    E_MI_HDMI_AUDIO_SAMPLERATE_88K,
    E_MI_HDMI_AUDIO_SAMPLERATE_96K,
    E_MI_HDMI_AUDIO_SAMPLERATE_176K,
    E_MI_HDMI_AUDIO_SAMPLERATE_192K,
    E_MI_HDMI_AUDIO_SAMPLERATE_MAX,
} MI_HDMI_SampleRate_e;

typedef enum
{
    E_MI_HDMI_BIT_DEPTH_8 = 8,
    E_MI_HDMI_BIT_DEPTH_16 = 16,
    E_MI_HDMI_BIT_DEPTH_18 = 18,
    E_MI_HDMI_BIT_DEPTH_20 = 20,
    E_MI_HDMI_BIT_DEPTH_24 = 24,
    E_MI_HDMI_BIT_DEPTH_32 = 32,
    E_MI_HDMI_BIT_DEPTH_MAX,
} MI_HDMI_BitDepth_e;

typedef enum
{
    E_MI_HDMI_ACODE_PCM,
    E_MI_HDMI_ACODE_NON_PCM,
    E_MI_HDMI_ACODE_MAX,
} MI_HDMI_AudioCodeType_e;

typedef enum
{
    E_MI_HDMI_INFOFRAME_TYPE_AVI,
    E_MI_HDMI_INFOFRAME_TYPE_SPD,
    E_MI_HDMI_INFOFRAME_TYPE_AUDIO,
    E_MI_HDMI_INFOFRAME_TYPE_MAX,
} MI_HDMI_InfoFrameType_e;

typedef enum
{
    E_MI_HDMI_VIDEO_AFD_SameAsPictureAR = 8,
    E_MI_HDMI_VIDEO_AFD_4_3_Center,
    E_MI_HDMI_VIDEO_AFD_16_9_Center,
    E_MI_HDMI_VIDEO_AFD_14_9_Center,
    E_MI_HDMI_VIDEO_AFD_Others = 15,
} MI_HDMI_VideoAfdRatio_e;

typedef enum
{
    E_MI_HDMI_SCAN_INFO_NO_DATA,
    E_MI_HDMI_SCAN_INFO_OVERSCANNED,
    E_MI_HDMI_SCAN_INFO_UNDERSCANNED,
    E_MI_HDMI_SCAN_INFO_FUTURE,
    E_MI_HDMI_SCAN_INFO_MAX,
} MI_HDMI_ScanInfo_e;

typedef enum
{
    E_MI_HDMI_COLORIMETRY_NO_DATA,
    E_MI_HDMI_COLORIMETRY_SMPTE170M,
    E_MI_HDMI_COLORIMETRY_ITUR709,
    E_MI_HDMI_COLORIMETRY_EXTEND,
    E_MI_HDMI_COLORIMETRY_MAX,
} MI_HDMI_Colorimetry_e;

typedef enum
{
    E_MI_HDMI_EXT_COLORIMETRY_XVYCC601,
    E_MI_HDMI_EXT_COLORIMETRY_XVYCC709,
    E_MI_HDMI_EXT_COLORIMETRY_SYCC601,
    E_MI_HDMI_EXT_COLORIMETRY_ADOBEYCC601,
    E_MI_HDMI_EXT_COLORIMETRY_ADOBERGB,
    E_MI_HDMI_EXT_COLORIMETRY_BT2020CYCC,
    E_MI_HDMI_EXT_COLORIMETRY_BT2020YCC,
    E_MI_HDMI_EXT_COLORIMETRY_BT2020RGB,
    E_MI_HDMI_EXT_COLORIMETRY_MAX,
} MI_HDMI_ExtColorimetry_e;

typedef enum
{
    E_MI_HDMI_ASPECT_RATIO_INVALID,
    E_MI_HDMI_ASPECT_RATIO_4TO3,
    E_MI_HDMI_ASPECT_RATIO_16TO9,
    E_MI_HDMI_ASPECT_RATIO_21TO9,
    E_MI_HDMI_ASPECT_RATIO_MAX,
} MI_HDMI_AspectRatio_e;

typedef enum
{
    E_MI_HDMI_YCC_QUANTIZATION_LIMITED_RANGE,
    E_MI_HDMI_YCC_QUANTIZATION_FULL_RANGE,
    E_MI_HDMI_YCC_QUANTIZATION_MAX,
} MI_HDMI_YccQuantRange_e;

typedef MI_S32 (*MI_HDMI_EventCallBack)(MI_HDMI_DeviceId_e, MI_HDMI_EventType_e, void *, void *);

typedef struct MI_HDMI_InitParam_s
{
    MI_HDMI_EventCallBack pfnHdmiEventCallback;
    void *pCallBackArgs;
} MI_HDMI_InitParam_t;

typedef struct MI_HDMI_VideoAttr_s
{
    MI_BOOL bEnableVideo;
    MI_HDMI_TimingType_e eTimingType;
    MI_HDMI_OutputMode_e eOutputMode;
    MI_HDMI_ColorType_e eColorType;
    MI_HDMI_ColorType_e eInColorType;
    MI_HDMI_DeepColor_e eDeepColorMode;
} MI_HDMI_VideoAttr_t;

typedef struct MI_HDMI_AudioAttr_s
{
    MI_BOOL bEnableAudio;
    MI_BOOL bIsMultiChannel;
    MI_HDMI_SampleRate_e eSampleRate;
    MI_HDMI_BitDepth_e eBitDepth;
    MI_HDMI_AudioCodeType_e eCodeType;
} MI_HDMI_AudioAttr_t;

typedef struct MI_HDMI_EnInfoFrame_s
{
    MI_BOOL bEnableAviInfoFrame;
    MI_BOOL bEnableAudInfoFrame;
    MI_BOOL bEnableSpdInfoFrame;
} MI_HDMI_EnInfoFrame_t;

typedef struct MI_HDMI_Attr_s
{
    MI_BOOL bConnect;
    MI_HDMI_VideoAttr_t stVideoAttr;
    MI_HDMI_AudioAttr_t stAudioAttr;
    MI_HDMI_EnInfoFrame_t stEnInfoFrame;
} MI_HDMI_Attr_t;

typedef struct MI_HDMI_Edid_s
{
    MI_BOOL bEdidValid;
    MI_U32 u32Edidlength;
    MI_U8 au8Edid[512];
} MI_HDMI_Edid_t;

typedef struct MI_HDMI_Sink_Info_s
{
    MI_BOOL bConnected;
    MI_BOOL bSupportHdmi;
    MI_HDMI_TimingType_e eNativeTimingType;
    MI_BOOL abVideoFmtSupported[49];
    MI_BOOL bSupportYCbCr444;
    MI_BOOL bSupportYCbCr422;
    MI_BOOL bSupportYCbCr;
    MI_BOOL bSupportxvYcc601;
    MI_BOOL bSupportxvYcc709;
    MI_U8 u8MdBit;
    MI_BOOL abAudioFmtSupported[8];
    MI_U32 au32AudioSampleRateSupported[10];
    MI_U32 u32MaxPcmChannels;
    MI_U8 u8Speaker;
    MI_U8 au8IdManufactureName[4];
    MI_U32 u32IdProductCode;
    MI_U32 u32IdSerialNumber;
    MI_U32 u32WeekOfManufacture;
    MI_U32 u32YearOfManufacture;
    MI_U8 u8Version;
    MI_U8 u8Revision;
    MI_U8 u8EdidExternBlockNum;
    MI_U8 au8IeeRegId[3];
    MI_U8 u8PhyAddr_A;
    MI_U8 u8PhyAddr_B;
    MI_U8 u8PhyAddr_C;
    MI_U8 u8PhyAddr_D;
    MI_BOOL bSupportDviDual;
    MI_BOOL bSupportDeepColorYcbcr444;
    MI_BOOL bSupportDeepColor30Bit;
    MI_BOOL bSupportDeepColor36Bit;
    MI_BOOL bSupportDeepColor48Bit;
    MI_BOOL bSupportAi;
    MI_U32 u8MaxTmdsClock;
    MI_BOOL bILatencyFieldsPresent;
    MI_BOOL bLatencyFieldsPresent;
    MI_BOOL bHdmiVideoPresent;
    MI_U8 u8VideoLatency;
    MI_U8 u8AudioLatency;
    MI_U8 u8InterlacedVideoLatency;
    MI_U8 u8InterlacedAudioLatency;
} MI_HDMI_SinkInfo_t;

typedef struct MI_HDMIAviInforFrameVer_s
{
    MI_BOOL bEnableAfdOverWrite;
    MI_U8 A0Value;
    MI_HDMI_ColorType_e eColorType;
    MI_HDMI_Colorimetry_e eColorimetry;
    MI_HDMI_ExtColorimetry_e eExtColorimetry;
    MI_HDMI_YccQuantRange_e eYccQuantRange;
    MI_HDMI_TimingType_e eTimingType;
    MI_HDMI_VideoAfdRatio_e eAfdRatio;
    MI_HDMI_ScanInfo_e eScanInfo;
    MI_HDMI_AspectRatio_e eAspectRatio;
} MI_HDMI_AviInfoFrameVer_t;

typedef struct MI_HDMI_AudInfoFrameVer_s
{
    MI_U32 u32ChannelCount;
    MI_HDMI_AudioCodeType_e eAudioCodeType;
    MI_HDMI_SampleRate_e eSampleRate;
} MI_HDMI_AudInfoFrameVer_t;

typedef struct MI_HDMI_SpdInfoFrame_s
{
    MI_U8 au8VendorName[8];
    MI_U8 au8ProductDescription[16];
} MI_HDMI_SpdInfoFrame_t;

typedef union
{
    MI_HDMI_AviInfoFrameVer_t stAviInfoFrame;
    MI_HDMI_AudInfoFrameVer_t stAudInfoFrame;
    MI_HDMI_SpdInfoFrame_t stSpdInfoFrame;
} MI_HDMI_InfoFrameUnit_u;

typedef struct MI_HDMI_InfoFrame_s
{
    MI_HDMI_InfoFrameType_e eInfoFrameType;
    MI_HDMI_InfoFrameUnit_u unInforUnit;
} MI_HDMI_InfoFrame_t;

typedef struct MI_HDMI_AnalogDrvCurrent_s
{
    MI_U8 u8DrvCurTap1Ch0;
    MI_U8 u8DrvCurTap1Ch1;
    MI_U8 u8DrvCurTap1Ch2;
    MI_U8 u8DrvCurTap1Ch3;
    MI_U8 u8DrvCurTap2Ch0;
    MI_U8 u8DrvCurTap2Ch1;
    MI_U8 u8DrvCurTap2Ch2;
    MI_U8 u8DrvCurTap2Ch3;
    MI_U8 u8DrvCurPdRtermCh;
    MI_U8 u8DrvCurPdLdoPreDrvCh;
    MI_U8 u8DrvCurPdLdoMuxCh;
} MI_HDMI_AnalogDrvCurrent_t;

#endif
