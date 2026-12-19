#ifndef _CHIP_COMMON_HDMITX_HAL_PUB_HAL_HDMITX_ST_H_
#define _CHIP_COMMON_HDMITX_HAL_PUB_HAL_HDMITX_ST_H_

#include "int-ll64.h"
#include <linux/types.h>

typedef enum
{
    E_HAL_HDMITX_QUERY_RET_OK = 0,
    E_HAL_HDMITX_QUERY_RET_CFGERR = 1,
    E_HAL_HDMITX_QUERY_RET_NOTSUPPORT = 2,
    E_HAL_HDMITX_QUERY_RET_NONEED = 3,
    E_HAL_HDMITX_QUERY_RET_ERR = 4,
} HalHdmitxQueryRet_e;

typedef enum
{
    E_HAL_HDMITX_QUERY_INIT = 0,
    E_HAL_HDMITX_QUERY_DEINIT = 1,
    E_HAL_HDMITX_QUERY_ATTR_BEGIN = 2,
    E_HAL_HDMITX_QUERY_ATTR = 3,
    E_HAL_HDMITX_QUERY_ATTR_END = 4,
    E_HAL_HDMITX_QUERY_SIGNAL = 5,
    E_HAL_HDMITX_QUERY_MUTE = 6,
    E_HAL_HDMITX_QUERY_ANALOG_DRV_CUR = 7,
    E_HAL_HDMITX_QUERY_SINK_INFO = 8,
    E_HAL_HDMITX_QUERY_INFO_FRAME = 9,
    E_HAL_HDMITX_QUERY_DEBUG_LEVEL = 10,
    E_HAL_HDMITX_QUERY_HPD = 11,
    E_HAL_HDMITX_QUERY_CLK_SET = 12,
    E_HAL_HDMITX_QUERY_CLK_GET = 13,
    E_HAL_HDMITX_QUERY_FORCE_CFG_SET = 14,
    E_HAL_HDMITX_QUERY_FORCE_CFG_GET = 15,
    E_HAL_HDMITX_QUERY_MAX = 16,
} HalHdmitxQueryType_e;

typedef enum
{
    E_HAL_HDMITX_COLOR_RGB444 = 1,
    E_HAL_HDMITX_COLOR_YUV444 = 2,
    E_HAL_HDMITX_COLOR_YUV422 = 4,
    E_HAL_HDMITX_COLOR_YUV420 = 8,
    E_HAL_HDMITX_COLOR_AUTO = 16,
} HalHdmitxColorType_e;

typedef enum
{
    E_HAL_HDMITX_OUTPUT_MODE_DVI = 0,
    E_HAL_HDMITX_OUTPUT_MODE_DVI_HDCP = 1,
    E_HAL_HDMITX_OUTPUT_MODE_HDMI = 2,
    E_HAL_HDMITX_OUTPUT_MODE_HDMI_HDCP = 3,
} HalHdmitxOutpuModeType_e;

typedef enum
{
    E_HAL_HDMITX_CD_NO_ID = 0,
    E_HAL_HDMITX_CD_24_BITS = 1,
    E_HAL_HDMITX_CD_30_BITS = 2,
    E_HAL_HDMITX_CD_36_BITS = 3,
    E_HAL_HDMITX_CD_48_BITS = 4,
} HalHdmitxColorDepthType_e;

typedef enum
{
    E_HAL_HDMITX_RES_720X480P_60HZ = 0,
    E_HAL_HDMITX_RES_720X576P_50HZ = 1,
    E_HAL_HDMITX_RES_1280X720P_60HZ = 2,
    E_HAL_HDMITX_RES_1280X720P_50HZ = 3,
    E_HAL_HDMITX_RES_1920X1080P_24HZ = 4,
    E_HAL_HDMITX_RES_1920X1080P_25HZ = 5,
    E_HAL_HDMITX_RES_1920X1080P_30HZ = 6,
    E_HAL_HDMITX_RES_1920X1080P_50HZ = 7,
    E_HAL_HDMITX_RES_1920X1080P_60HZ = 8,
    E_HAL_HDMITX_RES_3840X2160P_24HZ = 9,
    E_HAL_HDMITX_RES_3840X2160P_25HZ = 10,
    E_HAL_HDMITX_RES_3840X2160P_30HZ = 11,
    E_HAL_HDMITX_RES_3840X2160P_50HZ = 12,
    E_HAL_HDMITX_RES_3840X2160P_60HZ = 13,
    E_HAL_HDMITX_RES_1024X768P_60HZ = 14,
    E_HAL_HDMITX_RES_1366X768P_60HZ = 15,
    E_HAL_HDMITX_RES_1440X900P_60HZ = 16,
    E_HAL_HDMITX_RES_1280X800P_60HZ = 17,
    E_HAL_HDMITX_RES_1280X1024P_60HZ = 18,
    E_HAL_HDMITX_RES_1680X1050P_60HZ = 19,
    E_HAL_HDMITX_RES_1600X1200P_60HZ = 20,
    E_HAL_HDMITX_RES_2560X1440P_30HZ = 21,
    E_HAL_HDMITX_RES_1920X1200P_60HZ = 22,
    E_HAL_HDMITX_RES_1280X720P_2997HZ = 23,
    E_HAL_HDMITX_RES_1280X720P_5994HZ = 24,
    E_HAL_HDMITX_RES_1920X1080P_2997HZ = 25,
    E_HAL_HDMITX_RES_1920X1080P_5994HZ = 26,
    E_HAL_HDMITX_RES_2560X1440P_50HZ = 27,
    E_HAL_HDMITX_RES_2560X1440P_60HZ = 28,
    E_HAL_HDMITX_RES_3840X2160P_2997HZ = 29,
    E_HAL_HDMITX_RES_1920X1080P_2398HZ = 30,
    E_HAL_HDMITX_RES_800X600P_60HZ = 31,
    E_HAL_HDMITX_RES_MAX = 32,
} HalHdmitxTimingResType_e;

typedef enum
{
    E_HAL_HDMITX_AUDIO_FREQ_NO_SIG = 0,
    E_HAL_HDMITX_AUDIO_FREQ_32K = 1,
    E_HAL_HDMITX_AUDIO_FREQ_44K = 2,
    E_HAL_HDMITX_AUDIO_FREQ_48K = 3,
    E_HAL_HDMITX_AUDIO_FREQ_88K = 4,
    E_HAL_HDMITX_AUDIO_FREQ_96K = 5,
    E_HAL_HDMITX_AUDIO_FREQ_176K = 6,
    E_HAL_HDMITX_AUDIO_FREQ_192K = 7,
    E_HAL_HDMITX_AUDIO_FREQ_NUM = 8,
} HalHdmitxAudioFreqType_e;

typedef enum
{
    E_HAL_HDMITX_AUDIO_CH_2 = 0,
    E_HAL_HDMITX_AUDIO_CH_8 = 1,
} HalHdmitxAudioChannelType_e;

typedef enum
{
    E_HAL_HDMITX_AUDIO_CODING_PCM = 0,
    E_HAL_HDMITX_AUDIO_CODING_NONPCM = 1,
} HalHdmitxAudioCodingType_e;

typedef enum
{
    E_HAL_HDMITX_AUDIO_FORMAT_PCM = 0,
    E_HAL_HDMITX_AUDIO_FORMAT_DSD = 1,
    E_HAL_HDMITX_AUDIO_FORMAT_HBR = 2,
    E_HAL_HDMITX_AUDIO_FORMAT_NA = 3,
} HalHdmitxAudioSourceFormat_e;

typedef enum
{
    E_HAL_HDMITX_MUTE_NONE = 0,
    E_HAL_HDMITX_MUTE_VIDEO = 1,
    E_HAL_HDMITX_MUTE_AUDIO = 2,
    E_HAL_HDMITX_MUTE_AVMUTE = 4,
} HalHdmitxMuteType_e;

typedef enum
{
    E_HAL_HDMITX_SINK_INFO_EDID_DATA = 0,
    E_HAL_HDMITX_SINK_INFO_HDMI_SUPPORT = 1,
    E_HAL_HDMITX_SINK_INFO_COLOR_FORMAT = 2,
    E_HAL_HDMITX_SINK_INFO_HPD_STATUS = 3,
    E_HAL_HDMITX_SINK_INFO_NUM = 4,
} HalHdmitxSinkInfoType_e;

typedef enum
{
    E_HAL_HDMITX_INFOFRAM_TYPE_AVI = 0,
    E_HAL_HDMITX_INFOFRAM_TYPE_SPD = 1,
    E_HAL_HDMITX_INFOFRAM_TYPE_AUDIO = 2,
    E_HAL_HDMITX_INFOFRAM_TYPE_MAX = 3,
} HalHdmitxInfoFrameType_e;

typedef enum
{
    E_HAL_HDMITX_STATUS_FLAG_ATTR_BEGIN = 1,
    E_HAL_HDMITX_STATUS_FLAG_ATTR = 2,
    E_HAL_HDMITX_STATUS_FLAG_ATTR_END = 4,
    E_HAL_HDMITX_STATUS_FLAG_SIGNAL = 8,
    E_HAL_HDMITX_STATUS_FLAG_AUDIO_MUTE = 16,
    E_HAL_HDMITX_STATUS_FLAG_VIDEO_MUTE = 32,
    E_HAL_HDMITX_STATUS_FLAG_AV_MUTE = 64,
    E_HAL_HDMITX_STATUS_FLAG_INFO_FRAME = 128,
} HalHdmitxStatusFlag_e;

typedef struct
{
    HalHdmitxQueryType_e enQueryType;
    void *pInCfg;
    u32 u32CfgSize;
} HalHdmitxQueryInConfig_t;

typedef struct
{
    HalHdmitxQueryRet_e enQueryRet;
    void (*pSetFunc)(void *, void *);
} HalHdmitxQueryOutConfig_t;

typedef struct
{
    HalHdmitxQueryInConfig_t stInCfg;
    HalHdmitxQueryOutConfig_t stOutCfg;
} HalHdmitxQueryConfig_t;

typedef struct
{
    bool bVideoEn;
    HalHdmitxColorType_e enInColor;
    HalHdmitxColorType_e enOutColor;
    HalHdmitxColorDepthType_e enColorDepth;
    HalHdmitxOutpuModeType_e enOutputMode;
    HalHdmitxTimingResType_e enTiming;
    bool bAudioEn;
    HalHdmitxAudioFreqType_e enAudioFreq;
    HalHdmitxAudioChannelType_e enAudioCh;
    HalHdmitxAudioCodingType_e enAudioCode;
    HalHdmitxAudioSourceFormat_e enAudioFmt;
} HalHdmitxAttrConfig_t;

typedef struct
{
    bool bMute;
    HalHdmitxMuteType_e enType;
} HalHdmitxMuteConfig_t;

typedef struct
{
    bool bEn;
} HalHdmitxSignalConfig_t;

typedef struct
{
    u8 u8BlockId;
    u8 au8EdidData[128];
} HalHdmitxSinkEdidDataConfig_t;

typedef struct
{
    bool bSupported;
} HalHdmitxSinkSupportHdmiConfig_t;

typedef struct
{
    HalHdmitxTimingResType_e enTiming;
    HalHdmitxColorType_e enColor;
} HalHdmitxSinkColorFormatConfig_t;

typedef struct
{
    bool bHpd;
} HalHdmitxSinkHpdStatusConfig_t;

typedef union
{
    HalHdmitxSinkEdidDataConfig_t stEdidData;
    HalHdmitxSinkSupportHdmiConfig_t stSupportedHdmi;
    HalHdmitxSinkColorFormatConfig_t stColoFmt;
    HalHdmitxSinkHpdStatusConfig_t stHpdStatus;
} HalHdmitxSinkInfoUnit_t;

typedef struct
{
    HalHdmitxSinkInfoType_e enType;
    HalHdmitxSinkInfoUnit_t stInfoUnit;
} HalHdmitxSinkInfoConfig_t;

typedef struct
{
    u8 u8DrvCurTap1Ch0;
    u8 u8DrvCurTap1Ch1;
    u8 u8DrvCurTap1Ch2;
    u8 u8DrvCurTap1Ch3;
    u8 u8DrvCurTap2Ch0;
    u8 u8DrvCurTap2Ch1;
    u8 u8DrvCurTap2Ch2;
    u8 u8DrvCurTap2Ch3;
    u8 u8DrvCurPdRtermCh;
    u8 u8DrvCurPdLdoPreDrvCh;
    u8 u8DrvCurPdLdoMuxCh;
} HalHdmitxAnaloDrvCurConfig_t;

typedef struct
{
    bool bEn;
    HalHdmitxInfoFrameType_e enType;
    u8 au8Data[128];
    u8 u8DataLen;
} HalHdmitxInfoFrameConfig_t;

typedef struct
{
    u8 u8GpioNum;
} HalHdmitxHpdConfig_t;

typedef struct
{
    bool bEn[1];
    u32 u32Rate[1];
    u32 u32Num;
} HalHdmitxClkConfig_t;

typedef struct
{
    bool bOutputMode;
    HalHdmitxOutpuModeType_e enOutputMode;
} HalHdmitxForceAttrConfig_t;

#endif
