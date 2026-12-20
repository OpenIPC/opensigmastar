#include "../../../hal/pub/hal_hdmitx_st.h"
#include "../inc/drv_hdmitx_ctx.h"
#include "../../mihdmitx/pub/mhal_hdmitx_datatype.h"
#include "cam_os_wrapper.h"
#include "../../../hal/pub/hal_hdmitx_if.h"
#include "../inc/drv_hdmitx_os.h"

#undef inline
#define inline inline __attribute__((unused)) notrace

#define HAL_HDMITX_CLK_NUM          1
#define HAL_HDMITX_CLK_RATE_SETTING {432000000}
#define HAL_HDMITX_CLK_ON_SETTING   {1}
#define HAL_HDMITX_CLK_OFF_SETTING  {0}

#define HDMITX_DBG_LEVEL_DRV_IF 0x00010000

#define PRINT_NONE "\33[m"
#define PRINT_RED  "\33[1;31m"

#define HDMITX_MSG(dbglv, _fmt, _args...)     \
    do                                        \
        if (_gu32HdmitxDbgLevel & dbglv)      \
        {                                     \
            CamOsPrintf(_fmt, ##_args);       \
        }                                     \
    while (0)

#define HDMITX_ERR(_fmt, _args...)                          \
    do                                                      \
    {                                                       \
        CamOsPrintf(PRINT_RED _fmt PRINT_NONE, ##_args);    \
    } while (0)

#define PARSING_HAL_QUERY_TYPE(x)                                     \
    (x == E_HAL_HDMITX_QUERY_INIT             ? "INIT"                \
     : x == E_HAL_HDMITX_QUERY_DEINIT         ? "DEINIT"              \
     : x == E_HAL_HDMITX_QUERY_ATTR_BEGIN     ? "ATTR_BEGIN"          \
     : x == E_HAL_HDMITX_QUERY_ATTR           ? "ATTR"                \
     : x == E_HAL_HDMITX_QUERY_ATTR_END       ? "ATTR_END"            \
     : x == E_HAL_HDMITX_QUERY_SIGNAL         ? "SIGNAL"              \
     : x == E_HAL_HDMITX_QUERY_MUTE           ? "MUTE"                \
     : x == E_HAL_HDMITX_QUERY_ANALOG_DRV_CUR ? "ANALOG_DRV_CUR"      \
     : x == E_HAL_HDMITX_QUERY_SINK_INFO      ? "SINK_INFO"           \
     : x == E_HAL_HDMITX_QUERY_INFO_FRAME     ? "INFO_FRAME"          \
     : x == E_HAL_HDMITX_QUERY_DEBUG_LEVEL    ? "DEBUG_LEVEL"         \
     : x == E_HAL_HDMITX_QUERY_HPD            ? "HPD"                 \
     : x == E_HAL_HDMITX_QUERY_CLK_SET        ? "CLK_SET"             \
     : x == E_HAL_HDMITX_QUERY_CLK_GET        ? "CLK_GET"             \
                                              : "UNKNOWN")

#define PARSING_HAL_QUERY_RET(x)                                  \
    (x == E_HAL_HDMITX_QUERY_RET_OK           ? "OK"              \
     : x == E_HAL_HDMITX_QUERY_RET_CFGERR     ? "CFGERR"          \
     : x == E_HAL_HDMITX_QUERY_RET_NOTSUPPORT ? "NOSUPPORT"       \
     : x == E_HAL_HDMITX_QUERY_RET_NONEED     ? "NONEED"          \
     : x == E_HAL_HDMITX_QUERY_RET_ERR        ? "ERR"             \
                                              : "UNKNOWN")

#define PARSING_DRV_COLOR_FMT(x)               \
    (x == E_MHAL_HDMITX_COLOR_RGB444   ? "RGB444" \
     : x == E_MHAL_HDMITX_COLOR_YUV444 ? "YUV444" \
     : x == E_MHAL_HDMITX_COLOR_YUV422 ? "YUV422" \
     : x == E_MHAL_HDMITX_COLOR_YUV420 ? "YUV420" \
     : x == E_MHAL_HDMITX_COLOR_AUTO   ? "AUTO"   \
                                       : "UNKNOWN")

#define PARSING_DRV_TIMING(x)                                     \
    (x == E_MHAL_HDMITX_RES_720X480P_60HZ     ? "720x480p60"      \
     : x == E_MHAL_HDMITX_RES_720X576P_50HZ   ? "720x576p50"      \
     : x == E_MHAL_HDMITX_RES_1280X720P_60HZ  ? "1280x720p60"     \
     : x == E_MHAL_HDMITX_RES_1280X720P_50HZ  ? "1280x720p50"     \
     : x == E_MHAL_HDMITX_RES_1920X1080P_24HZ ? "1920x1080p24"    \
     : x == E_MHAL_HDMITX_RES_1920X1080P_25HZ ? "1920x1080p25"    \
     : x == E_MHAL_HDMITX_RES_1920X1080P_30HZ ? "1920x1080p30"    \
     : x == E_MHAL_HDMITX_RES_1920X1080P_50HZ ? "1920x1080p50"    \
     : x == E_MHAL_HDMITX_RES_1920X1080P_60HZ ? "1920x1080p60"    \
     : x == E_MHAL_HDMITX_RES_3840X2160P_24HZ ? "3840x2160p24"    \
     : x == E_MHAL_HDMITX_RES_3840X2160P_25HZ ? "3840x2160p25"    \
     : x == E_MHAL_HDMITX_RES_3840X2160P_30HZ ? "3840x2160p30"    \
     : x == E_MHAL_HDMITX_RES_3840X2160P_50HZ ? "3840x2160p50"    \
     : x == E_MHAL_HDMITX_RES_3840X2160P_60HZ ? "3840x2160p60"    \
     : x == E_MHAL_HDMITX_RES_1024X768P_60HZ  ? "1024x768p60"     \
     : x == E_MHAL_HDMITX_RES_1366X768P_60HZ  ? "1366x768p60"     \
     : x == E_MHAL_HDMITX_RES_1440X900P_60HZ  ? "1440x900p60"     \
     : x == E_MHAL_HDMITX_RES_1280X800P_60HZ  ? "1280x800p60"     \
     : x == E_MHAL_HDMITX_RES_1280X1024P_60HZ ? "1280x1024p60"    \
     : x == E_MHAL_HDMITX_RES_1680X1050P_60HZ ? "1680x1050p60"    \
     : x == E_MHAL_HDMITX_RES_1600X1200P_60HZ ? "1600x1200p60"    \
     : x == E_MHAL_HDMITX_RES_2560X1440P_30HZ ? "2560x1440p30"    \
     : x == E_MHAL_HDMITX_RES_1920X1200P_60HZ ? "1920x1200p60"    \
     : x == E_MHAL_HDMITX_RES_1920X1080P_5994HZ ? "1920x1080p5994" \
     : x == E_MHAL_HDMITX_RES_1920X1080P_2997HZ ? "1920x1080p2997" \
     : x == E_MHAL_HDMITX_RES_1280X720P_5994HZ  ? "1280x720p5994"  \
     : x == E_MHAL_HDMITX_RES_1280X720P_2997HZ  ? "1280x720p2997"  \
     : x == E_MHAL_HDMITX_RES_2560X1440P_50HZ   ? "2560x1440p50"   \
     : x == E_MHAL_HDMITX_RES_2560X1440P_60HZ   ? "2560x1440p60"   \
     : x == E_MHAL_HDMITX_RES_3840X2160P_2997HZ ? "3840x2160p2997" \
     : x == E_MHAL_HDMITX_RES_1920X1080P_2398HZ ? "1920x1080p2398" \
     : x == E_MHAL_HDMITX_RES_800X600P_60HZ     ? "800x600p60"     \
                                                : "UNKNOWN")

#define PARSING_DRV_AVI_INFO_COLORIMETRY(x)                   \
    (x == E_MHAL_HDMITX_COLORIMETRY_NO_DATA     ? "NO_DATA"   \
     : x == E_MHAL_HDMITX_COLORIMETRY_SMPTE170M ? "SMPTE170M" \
     : x == E_MHAL_HDMITX_COLORIMETRY_ITUR709   ? "ITUR709"   \
     : x == E_MHAL_HDMITX_COLORIMETRY_EXTEND    ? "EXTEND"    \
                                                : "UNKNOWN")

#define PARSING_DRV_AVI_INFO_EXT_COLORIMETRY(x)                     \
    (x == E_MHAL_HDMITX_EXT_COLORIMETRY_XVYCC601      ? "XVYCC601"    \
     : x == E_MHAL_HDMITX_EXT_COLORIMETRY_XVYCC709    ? "XVYCC709"    \
     : x == E_MHAL_HDMITX_EXT_COLORIMETRY_SYCC601     ? "SYCC601"     \
     : x == E_MHAL_HDMITX_EXT_COLORIMETRY_ADOBEYCC601 ? "ADOBEYCC601" \
     : x == E_MHAL_HDMITX_EXT_COLORIMETRY_ADOBERGB    ? "ADOBERGB"    \
     : x == E_MHAL_HDMITX_EXT_COLORIMETRY_BT2020CYCC  ? "BT2020CYCC"  \
     : x == E_MHAL_HDMITX_EXT_COLORIMETRY_BT2020YCC   ? "BT2020YCC"   \
     : x == E_MHAL_HDMITX_EXT_COLORIMETRY_BT2020RGB   ? "BT2020RGB"   \
                                                      : "UNKNOWN")

#define PARSING_DRV_AVI_INFO_ASPECTRATIO(x)                \
    (x == E_MHAL_HDMITX_ASPECT_RATIO_INVALID ? "INVALID" \
     : x == E_MHAL_HDMITX_ASPECT_RATIO_4TO3  ? "4To3"    \
     : x == E_MHAL_HDMITX_ASPECT_RATIO_16TO9 ? "16To9"   \
     : x == E_MHAL_HDMITX_ASPECT_RATIO_21TO9 ? "21To9"   \
                                             : "UNKNOWN")

#define PARSING_DRV_AVI_INFO_YCC_QUANT_RANE(x)                     \
    (x == E_MHAL_HDMITX_YCC_QUANTIZATION_LIMITED_RANGE ? "LIMIT" \
     : x == E_MHAL_HDMITX_YCC_QUANTIZATION_FULL_RANGE  ? "FULL"  \
                                                       : "UNKNOWN")

#define PARSING_DRV_AVI_INFO_AFD_RATIO(x)                            \
    (x == E_MHAL_HDMITX_VIDEO_AFD_SameAsPictureAR ? "SameAsPictureAR" \
     : x == E_MHAL_HDMITX_VIDEO_AFD_4_3_Center    ? "4_3_Center"      \
     : x == E_MHAL_HDMITX_VIDEO_AFD_16_9_Center   ? "16_9_Center"     \
     : x == E_MHAL_HDMITX_VIDEO_AFD_14_9_Center   ? "14_9_Center"     \
     : x == E_MHAL_HDMITX_VIDEO_AFD_Others        ? "Other"           \
                                                  : "UNKNOWN")

#define PARSING_DRV_AVI_INFO_SCAN_INFO(x)                       \
    (x == E_MHAL_HDMITX_SCAN_INFO_NO_DATA        ? "NO_DATA"   \
     : x == E_MHAL_HDMITX_SCAN_INFO_OVERSCANNED  ? "OVERSCAN"  \
     : x == E_MHAL_HDMITX_SCAN_INFO_UNDERSCANNED ? "UNDERSCAN" \
     : x == E_MHAL_HDMITX_SCAN_INFO_FUTURE       ? "FUTURE"    \
                                                 : "UNKNOWN")

#define PARSING_DRV_AUD_INFO_CODE(x)                   \
    (x == E_MHAL_HDMITX_AUDIO_CODE_PCM       ? "PCM"     \
     : x == E_MHAL_HDMITX_AUDIO_CODE_NON_PCM ? "NON_PCM" \
                                             : "UNKNOWN")

#define PARSING_DRV_AUD_INFO_SAMPLE(x)                                 \
    (x == E_MHAL_HDMITX_AUDIO_SAMPLERATE_UNKNOWN ? "UNKNOWN_SAMPLE"  \
     : x == E_MHAL_HDMITX_AUDIO_SAMPLERATE_32K   ? "32K"             \
     : x == E_MHAL_HDMITX_AUDIO_SAMPLERATE_44K   ? "44K"             \
     : x == E_MHAL_HDMITX_AUDIO_SAMPLERATE_48K   ? "48K"             \
     : x == E_MHAL_HDMITX_AUDIO_SAMPLERATE_88K   ? "88K"             \
     : x == E_MHAL_HDMITX_AUDIO_SAMPLERATE_96K   ? "96K"             \
     : x == E_MHAL_HDMITX_AUDIO_SAMPLERATE_176K  ? "176K"            \
     : x == E_MHAL_HDMITX_AUDIO_SAMPLERATE_192K  ? "192K"            \
                                                 : "UNKNOWN")

#define DRV_HDMITX_IF_SPD_INFOFRAME_DATA_SIZE 25
#define DRV_HDMITX_IF_AVI_INFOFRAME_DATA_SIZE 13
#define DRV_HDMITX_IF_AUD_INFOFRAME_DATA_SIZE 7

typedef enum
{
    E_DRV_HDMITX_IF_SPD_SOURCE_INFO_UNKNOWN,
    E_DRV_HDMITX_IF_SPD_SOURCE_INFO_DIGITAL_STB,
    E_DRV_HDMITX_IF_SPD_SOURCE_INFO_DVD_PLAYER,
    E_DRV_HDMITX_IF_SPD_SOURCE_INFO_D_VHS,
    E_DRV_HDMITX_IF_SPD_SOURCE_INFO_HDD_VIDEO_RECORDER,
    E_DRV_HDMITX_IF_SPD_SOURCE_INFO_DVC,
    E_DRV_HDMITX_IF_SPD_SOURCE_INFO_DSC,
    E_DRV_HDMITX_IF_SPD_SOURCE_INFO_VIDEO_CD,
    E_DRV_HDMITX_IF_SPD_SOURCE_INFO_GAME,
    E_DRV_HDMITX_IF_SPD_SOURCE_INFO_PC_GENERAL,
    E_DRV_HDMITX_IF_SPD_SOURCE_INFO_BULE_RAY_DISC,
    E_DRV_HDMITX_IF_SPD_SOURCE_INFO_SUPER_AUDIO_CD,
    E_DRV_HDMITX_IF_SPD_SOURCE_INFO_HD_DVD,
    E_DRV_HDMITX_IF_SPD_SOURCE_INFO_PMP,
    E_DRV_HDMITX_IF_SPD_SOURCE_INFO_MAX,
} DrvHdmitxIfSpdSourceInfo_e;

bool __DrvHdmitxIfTransAviInfoFrame(MhalHdmitxAviInfoFrameConfig_t *pstAviCfg, u8 *pu8InfoData);
bool __DrvHdmitxIfTransSpdInfoFrame(MhalHdmitxSpdInfoFrameConfig_t *pstSpdCfg, u8 *pu8InfoData);
bool __DrvHdmixIfTransAudioInfoFrame(MhalHdmitxAudInfoFrameConfig_t *pstAudCfg, u8 *pu8InfoData);
inline HalHdmitxColorType_e _DrvHdmitxIfTransColorTypeToHal(MhalHdmitxColorType_e enColor);
MhalHdmitxColorType_e _DrvHdmitxIfTransColorTypeToMhal(HalHdmitxColorType_e enColor);
inline HalHdmitxOutpuModeType_e _DrvHdmitxIfTransOutpuModeToHal(MhalHdmitxOutpuModeType_e enOutputMode);
inline HalHdmitxColorDepthType_e _DrvHdmitxIfTransColorDepthToHal(MhalHdmitxColorDepthType_e enColorDepth);
inline HalHdmitxTimingResType_e _DrvHdmitxIfTransTimingResypeToHal(MhaHdmitxTimingResType_e enTiming);
inline HalHdmitxAudioFreqType_e _DrvHdmitxIfTransAudioFreqToHal(MhalHdmitxAudioFreqType_e enAudioFreq);
inline HalHdmitxAudioChannelType_e _DrvHdmitxIfTransAudioChTohal(MhalHdmitxAudioChannelType_e enAudioCh);
inline HalHdmitxAudioCodingType_e _DrvHdmitxIfTransAudioCodingToHal(MhalHdmitxAudioCodingType_e enAudioCoding);
inline HalHdmitxAudioSourceFormat_e _DrvHdmitxIfTransAudioSrcFmtToHal(MhalHdmitxAudioSourceFormat_e enAudioSrcFmt);
inline HalHdmitxSinkInfoType_e _DrvHdmitxIfTransSinkInfoTypeToHal(MhalHdmitxSinkInfoType_e enSinkType);
HalHdmitxMuteType_e _DrvHdmitxIfTransMuteTypeToHal(MhalHdmitxMuteType_e enMute);
inline bool _DrvHdmitxIfTransInfoFrameToHal(MhalHdmitxInfoFrameConfig_t *pstMhalCfg, HalHdmitxInfoFrameConfig_t *pstHalCfg);
inline bool _DrvHdmitxIfSetClkOn(void *pCtx);
inline bool _DrvHdmitxIfSetClkOff(void *pCtx);
inline bool _DrvHdmitxIfExecuteQuery(void *pCtx, HalHdmitxQueryConfig_t *pstQueryCfg);
inline MhalHdmitxRet_e DrvHdmitxIfSetClk(void *pCtx, bool *pbEn, u32 *pu32ClkRate, u32 u32ClkNum);
inline MhalHdmitxRet_e DrvHdmitxIfGetClk(void *pCtx, bool *pbEn, u32 *pu32ClkRate, u32 u32ClkNum);
MhalHdmitxRet_e DrvHdmitxIfCreateInstance(void **pCtx, u32 u32Id);
MhalHdmitxRet_e DrvHdmitxIfGetInstance(void **pCtx, u32 u32Id);
MhalHdmitxRet_e DrvHdmitxIfDestoryInstance(void *pCtx);
MhalHdmitxRet_e DrvHdmitxIfSetAttrBegin(void *pCtx);
MhalHdmitxRet_e DrvHdmitxIfSetAttr(void *pCtx, MhalHdmitxAttrConfig_t *pstAttrCfg);
MhalHdmitxRet_e DrvHdmitxIfSetAttrEnd(void *pCtx);
MhalHdmitxRet_e DrvHdmitxIfSetMute(void *pCtx, MhalHdmitxMuteConfig_t *pstMuteCfg);
MhalHdmitxRet_e DrvHdmitxIfSetSignal(void *pCtx, MhalHdmitxSignalConfig_t *pstSignalCfg);
MhalHdmitxRet_e DrvHdmitxIfGetSinkInfo(void *pCtx, MhalHdmitxSinkInfoConfig_t *pstSinkInfoCfg);
MhalHdmitxRet_e DrvHdmitxIfSetInfoFrame(void *pCtx, MhalHdmitxInfoFrameConfig_t *pstInfoFrameCfg);
MhalHdmitxRet_e DrvHdmitxIfSetAnalogDrvCur(void *pCtx, MhalHdmitxAnaloDrvCurConfig_t *pstDrvCurCfg);
MhalHdmitxRet_e DrvHdmitxIfSetDebugLevel(void *pCtx, u32 u32DbgLevel);
MhalHdmitxRet_e DrvHdmitxIfSetHpdConfig(void *pCtx, MhalHdmitxHpdConfig_t *pstHpdCfg);

u32 _gu32HdmitxDbgLevel = 0;

u8 _gu8AviCmrTbl[E_MHAL_HDMITX_RES_MAX] = {0x48, 0x48, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8,
                                           0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8};

u8 _gu8AviVicTbl[E_MHAL_HDMITX_RES_MAX] = {
    2, 17, 4, 19, 32, 33, 34, 31, 16, 0, 0, 0, 96, 97, 0, 0, 0, 0, 0, 0, 0,
};

u8 _gu8AudChStatus3[E_MHAL_HDMITX_AUDIO_SAMPLERATE_MAX] = {
    0x02, 0x03, 0x00, 0x02, 0x08, 0x0A, 0x0C, 0x0E,
};

bool __DrvHdmitxIfTransAviInfoFrame(MhalHdmitxAviInfoFrameConfig_t *pstAviCfg, u8 *pu8InfoData)
{
    u16 value;

    HDMITX_MSG(HDMITX_DBG_LEVEL_DRV_IF, "%s %d, %s A0=%d %s %d %s %s %s %s %s %s\n", __FUNCTION__, 97,
               PARSING_DRV_AVI_INFO_SCAN_INFO(pstAviCfg->enScanInfo), pstAviCfg->A0Value,
               PARSING_DRV_COLOR_FMT(pstAviCfg->enColorType), pstAviCfg->bEnableAfdOverWrite,
               PARSING_DRV_AVI_INFO_AFD_RATIO(pstAviCfg->enAfdRatio),
               PARSING_DRV_AVI_INFO_ASPECTRATIO(pstAviCfg->enAspectRatio),
               PARSING_DRV_AVI_INFO_COLORIMETRY(pstAviCfg->enColorimetry),
               PARSING_DRV_AVI_INFO_EXT_COLORIMETRY(pstAviCfg->enExtColorimetry),
               PARSING_DRV_TIMING(pstAviCfg->enTimingType),
               PARSING_DRV_AVI_INFO_YCC_QUANT_RANE(pstAviCfg->enYccQuantRange));

    memset(pu8InfoData, 0, sizeof(u8) * DRV_HDMITX_IF_AVI_INFOFRAME_DATA_SIZE);

    value = pstAviCfg->enColorType == E_MHAL_HDMITX_COLOR_YUV422   ? (1 << 5)
            : pstAviCfg->enColorType == E_MHAL_HDMITX_COLOR_YUV444 ? (2 << 5)
            : pstAviCfg->enColorType == E_MHAL_HDMITX_COLOR_YUV420 ? (3 << 5)
                                                                   : (0 << 5);
    value |= pstAviCfg->A0Value == 0x01 ? 0x10 : 0x00;
    value |= pstAviCfg->enScanInfo;
    pu8InfoData[0] = value & 0xFF;

    if (pstAviCfg->enTimingType >= E_MHAL_HDMITX_RES_720X480P_60HZ
        && pstAviCfg->enTimingType <= E_MHAL_HDMITX_RES_720X576P_50HZ)
    {
        value = _gu8AviCmrTbl[pstAviCfg->enTimingType];
        value |= pstAviCfg->enAspectRatio << 4;
    }
    else
    {
        value = _gu8AviCmrTbl[pstAviCfg->enTimingType];
    }

    if (pstAviCfg->bEnableAfdOverWrite)
    {
        value |= pstAviCfg->enAfdRatio & 0x0F;
    }

    if (pstAviCfg->enColorimetry != E_MHAL_HDMITX_COLORIMETRY_MAX)
    {
        value = (value & 0x3F) | (((u8)pstAviCfg->enColorimetry & 0x03) << 6);
    }
    pu8InfoData[1] = value & 0XFF;

    value = pstAviCfg->enExtColorimetry;

    value          = (value > 6) ? 6 : value;
    pu8InfoData[2] = (value << 4) & 0x0070;

    if (pstAviCfg->enColorType == E_MHAL_HDMITX_COLOR_RGB444)
    {
        if (pstAviCfg->enYccQuantRange == E_MHAL_HDMITX_YCC_QUANTIZATION_LIMITED_RANGE)
        {
            value = 1;
        }
        else if (pstAviCfg->enYccQuantRange == E_MHAL_HDMITX_YCC_QUANTIZATION_FULL_RANGE)
        {
            value = 2;
        }
        else
        {
            value = 0;
        }
        pu8InfoData[2] |= (value << 2) & 0x0C;
        pu8InfoData[4] = 0x00 & 0xC0;
    }
    else
    {
        if (pstAviCfg->enYccQuantRange == E_MHAL_HDMITX_YCC_QUANTIZATION_LIMITED_RANGE)
        {
            value = 0;
        }
        else if (pstAviCfg->enYccQuantRange == E_MHAL_HDMITX_YCC_QUANTIZATION_FULL_RANGE)
        {
            value = 1;
        }
        else
        {
            value = 3;
        }
        pu8InfoData[2] |= 0x00 & 0x0C;
        pu8InfoData[4] = (value << 6) & 0xC0;
    }

    value = _gu8AviVicTbl[pstAviCfg->enTimingType];
    if (((pstAviCfg->enTimingType >= E_MHAL_HDMITX_RES_720X480P_60HZ)
         && (pstAviCfg->enTimingType <= E_MHAL_HDMITX_RES_720X576P_50HZ))
        && (pstAviCfg->enAspectRatio == E_MHAL_HDMITX_ASPECT_RATIO_16TO9))
    {
        value += 1;
    }
    else if (pstAviCfg->enAspectRatio == E_MHAL_HDMITX_ASPECT_RATIO_21TO9)
    {
        u8 AR21_9MappingTbl[14][2] = {{60, 65}, {61, 66}, {62, 67}, {19, 68}, {4, 69},  {41, 70}, {47, 71},
                                      {32, 72}, {33, 73}, {34, 74}, {31, 75}, {16, 76}, {64, 77}, {63, 78}};

        if ((value >= 93) && (value <= 97))
        {
            value += 10;
        }
        else if ((pstAviCfg->enTimingType == E_MHAL_HDMITX_RES_3840X2160P_24HZ)
                 || (pstAviCfg->enTimingType == E_MHAL_HDMITX_RES_3840X2160P_25HZ)
                 || (pstAviCfg->enTimingType == E_MHAL_HDMITX_RES_3840X2160P_30HZ)
                 || (pstAviCfg->enTimingType == E_MHAL_HDMITX_RES_3840X2160P_2997HZ))
        {
            if (pstAviCfg->enTimingType == E_MHAL_HDMITX_RES_3840X2160P_24HZ)
            {
                value += 103;
            }
            else if (pstAviCfg->enTimingType == E_MHAL_HDMITX_RES_3840X2160P_25HZ)
            {
                value += 104;
            }
            else if ((pstAviCfg->enTimingType == E_MHAL_HDMITX_RES_3840X2160P_30HZ)
                     || (pstAviCfg->enTimingType == E_MHAL_HDMITX_RES_3840X2160P_2997HZ))
            {
                value += 105;
            }
        }
        else if ((value > 78) && (value <= 92))
        {
        }
        else
        {
            u8   i         = 0;
            bool bValidVIC = 0;

            for (i = 0; i < 14; i++)
            {
                if (AR21_9MappingTbl[i][0] == value)
                {
                    value     = AR21_9MappingTbl[i][1];
                    bValidVIC = 1;
                    break;
                }
            }

            if (!bValidVIC)
            {
                HDMITX_ERR("%s %d:: Invalid VIC Code for 21:9 Aspect Ratio!!!\r\n", __FUNCTION__, 262);
            }
        }
    }
    pu8InfoData[3] = value & 0x7F;

    if (0)
    {
        pu8InfoData[4] = 0x01 & 0x0F;
    }
    else
    {
        pu8InfoData[4] = 0x00 & 0x0F;
    }
    return 1;
}

bool __DrvHdmitxIfTransSpdInfoFrame(MhalHdmitxSpdInfoFrameConfig_t *pstSpdCfg, u8 *pu8InfoData)
{
    HDMITX_MSG(HDMITX_DBG_LEVEL_DRV_IF, "%s %d, Vendor:%s, Product:%s\n", __FUNCTION__, 282, pstSpdCfg->au8VendorName,
               pstSpdCfg->au8ProductDescription);

    memset(pu8InfoData, 0, sizeof(u8) * DRV_HDMITX_IF_SPD_INFOFRAME_DATA_SIZE);
    memcpy(pu8InfoData, pstSpdCfg->au8VendorName, 8);
    memcpy(pu8InfoData + 8, pstSpdCfg->au8ProductDescription, 16);
    pu8InfoData[DRV_HDMITX_IF_SPD_INFOFRAME_DATA_SIZE - 1] = E_DRV_HDMITX_IF_SPD_SOURCE_INFO_DIGITAL_STB;
    return 1;
}

bool __DrvHdmixIfTransAudioInfoFrame(MhalHdmitxAudInfoFrameConfig_t *pstAudCfg, u8 *pu8InfoData)
{
    HDMITX_MSG(HDMITX_DBG_LEVEL_DRV_IF, "%s %d, Ch_%d, %s %s\n", __FUNCTION__, 295, pstAudCfg->u32ChannelCount,
               PARSING_DRV_AUD_INFO_CODE(pstAudCfg->enAudioCodeType),
               PARSING_DRV_AUD_INFO_SAMPLE(pstAudCfg->enSampleRate));

    memset(pu8InfoData, 0, sizeof(u8) * DRV_HDMITX_IF_AUD_INFOFRAME_DATA_SIZE);

    pu8InfoData[0] = pstAudCfg->enAudioCodeType == E_MHAL_HDMITX_AUDIO_CODE_PCM ? 0x00 : 0x01;
    pu8InfoData[1] = 0;
    pu8InfoData[2] = pstAudCfg->u32ChannelCount << 4;
    pu8InfoData[3] = _gu8AudChStatus3[pstAudCfg->enSampleRate];
    pu8InfoData[4] = 0x00;
    pu8InfoData[5] = 0x00;
    return 1;
}

inline HalHdmitxColorType_e _DrvHdmitxIfTransColorTypeToHal(MhalHdmitxColorType_e enColor)
{
    HalHdmitxColorType_e enHalColor;

    enHalColor = enColor == E_MHAL_HDMITX_COLOR_AUTO     ? E_HAL_HDMITX_COLOR_AUTO
                 : enColor == E_MHAL_HDMITX_COLOR_YUV444 ? E_HAL_HDMITX_COLOR_YUV444
                 : enColor == E_MHAL_HDMITX_COLOR_YUV422 ? E_HAL_HDMITX_COLOR_YUV422
                 : enColor == E_MHAL_HDMITX_COLOR_YUV420 ? E_HAL_HDMITX_COLOR_YUV420
                                                         : E_HAL_HDMITX_COLOR_RGB444;
    return enHalColor;
}

MhalHdmitxColorType_e _DrvHdmitxIfTransColorTypeToMhal(HalHdmitxColorType_e enColor)
{
    HalHdmitxColorType_e enMhalColor;

    enMhalColor = enColor == E_HAL_HDMITX_COLOR_AUTO     ? E_MHAL_HDMITX_COLOR_AUTO
                  : enColor == E_HAL_HDMITX_COLOR_YUV444 ? E_MHAL_HDMITX_COLOR_YUV444
                  : enColor == E_HAL_HDMITX_COLOR_YUV422 ? E_MHAL_HDMITX_COLOR_YUV422
                  : enColor == E_HAL_HDMITX_COLOR_YUV420 ? E_MHAL_HDMITX_COLOR_YUV420
                                                         : E_MHAL_HDMITX_COLOR_RGB444;
    return enMhalColor;
}

inline HalHdmitxOutpuModeType_e _DrvHdmitxIfTransOutpuModeToHal(MhalHdmitxOutpuModeType_e enOutputMode)
{
    HalHdmitxOutpuModeType_e enHalOutputMode;

    enHalOutputMode = enOutputMode == E_MHAL_HDMITX_OUTPUT_MODE_DVI        ? E_HAL_HDMITX_OUTPUT_MODE_DVI
                      : enOutputMode == E_MHAL_HDMITX_OUTPUT_MODE_DVI_HDCP ? E_HAL_HDMITX_OUTPUT_MODE_DVI_HDCP
                      : enOutputMode == E_MHAL_HDMITX_OUTPUT_MODE_HDMI     ? E_HAL_HDMITX_OUTPUT_MODE_HDMI
                                                                           : E_HAL_HDMITX_OUTPUT_MODE_HDMI_HDCP;

    return enHalOutputMode;
}

inline HalHdmitxColorDepthType_e _DrvHdmitxIfTransColorDepthToHal(MhalHdmitxColorDepthType_e enColorDepth)
{
    HalHdmitxColorDepthType_e enHalColorDepth;

    enHalColorDepth = enColorDepth == E_MHAL_HDMITX_CD_24_BITS   ? E_HAL_HDMITX_CD_24_BITS
                      : enColorDepth == E_MHAL_HDMITX_CD_30_BITS ? E_HAL_HDMITX_CD_30_BITS
                      : enColorDepth == E_MHAL_HDMITX_CD_36_BITS ? E_HAL_HDMITX_CD_36_BITS
                      : enColorDepth == E_MHAL_HDMITX_CD_48_BITS ? E_HAL_HDMITX_CD_48_BITS
                                                                 : E_HAL_HDMITX_CD_NO_ID;
    return enHalColorDepth;
}

inline HalHdmitxTimingResType_e _DrvHdmitxIfTransTimingResypeToHal(MhaHdmitxTimingResType_e enTiming)
{
    HalHdmitxTimingResType_e enHalTiming;

    enHalTiming = enTiming == E_MHAL_HDMITX_RES_720X480P_60HZ     ? E_HAL_HDMITX_RES_720X480P_60HZ
                  : enTiming == E_MHAL_HDMITX_RES_720X576P_50HZ   ? E_HAL_HDMITX_RES_720X576P_50HZ
                  : enTiming == E_MHAL_HDMITX_RES_1280X720P_60HZ  ? E_HAL_HDMITX_RES_1280X720P_60HZ
                  : enTiming == E_MHAL_HDMITX_RES_1280X720P_50HZ  ? E_HAL_HDMITX_RES_1280X720P_50HZ
                  : enTiming == E_MHAL_HDMITX_RES_1920X1080P_24HZ ? E_HAL_HDMITX_RES_1920X1080P_24HZ
                  : enTiming == E_MHAL_HDMITX_RES_1920X1080P_25HZ ? E_HAL_HDMITX_RES_1920X1080P_25HZ
                  : enTiming == E_MHAL_HDMITX_RES_1920X1080P_30HZ ? E_HAL_HDMITX_RES_1920X1080P_30HZ
                  : enTiming == E_MHAL_HDMITX_RES_1920X1080P_50HZ ? E_HAL_HDMITX_RES_1920X1080P_50HZ
                  : enTiming == E_MHAL_HDMITX_RES_1920X1080P_60HZ ? E_HAL_HDMITX_RES_1920X1080P_60HZ
                  : enTiming == E_MHAL_HDMITX_RES_3840X2160P_24HZ ? E_HAL_HDMITX_RES_3840X2160P_24HZ
                  : enTiming == E_MHAL_HDMITX_RES_3840X2160P_25HZ ? E_HAL_HDMITX_RES_3840X2160P_25HZ
                  : enTiming == E_MHAL_HDMITX_RES_3840X2160P_30HZ ? E_HAL_HDMITX_RES_3840X2160P_30HZ
                  : enTiming == E_MHAL_HDMITX_RES_3840X2160P_50HZ ? E_HAL_HDMITX_RES_3840X2160P_50HZ
                  : enTiming == E_MHAL_HDMITX_RES_3840X2160P_60HZ ? E_HAL_HDMITX_RES_3840X2160P_60HZ
                  : enTiming == E_MHAL_HDMITX_RES_1024X768P_60HZ  ? E_HAL_HDMITX_RES_1024X768P_60HZ
                  : enTiming == E_MHAL_HDMITX_RES_1366X768P_60HZ  ? E_HAL_HDMITX_RES_1366X768P_60HZ
                  : enTiming == E_MHAL_HDMITX_RES_1440X900P_60HZ  ? E_HAL_HDMITX_RES_1440X900P_60HZ
                  : enTiming == E_MHAL_HDMITX_RES_1280X800P_60HZ  ? E_HAL_HDMITX_RES_1280X800P_60HZ
                  : enTiming == E_MHAL_HDMITX_RES_1280X1024P_60HZ ? E_HAL_HDMITX_RES_1280X1024P_60HZ
                  : enTiming == E_MHAL_HDMITX_RES_1680X1050P_60HZ ? E_HAL_HDMITX_RES_1680X1050P_60HZ
                  : enTiming == E_MHAL_HDMITX_RES_1920X1200P_60HZ ? E_HAL_HDMITX_RES_1920X1200P_60HZ
                  : enTiming == E_MHAL_HDMITX_RES_1600X1200P_60HZ ? E_HAL_HDMITX_RES_1600X1200P_60HZ
                  : enTiming == E_MHAL_HDMITX_RES_2560X1440P_30HZ ? E_HAL_HDMITX_RES_2560X1440P_30HZ
                  : enTiming == E_MHAL_HDMITX_RES_1280X720P_2997HZ  ? E_HAL_HDMITX_RES_1280X720P_2997HZ
                  : enTiming == E_MHAL_HDMITX_RES_1280X720P_5994HZ  ? E_HAL_HDMITX_RES_1280X720P_5994HZ
                  : enTiming == E_MHAL_HDMITX_RES_1920X1080P_5994HZ ? E_HAL_HDMITX_RES_1920X1080P_5994HZ
                  : enTiming == E_MHAL_HDMITX_RES_1920X1080P_2997HZ ? E_HAL_HDMITX_RES_1920X1080P_2997HZ
                  : enTiming == E_MHAL_HDMITX_RES_2560X1440P_50HZ   ? E_HAL_HDMITX_RES_2560X1440P_50HZ
                  : enTiming == E_MHAL_HDMITX_RES_2560X1440P_60HZ   ? E_HAL_HDMITX_RES_2560X1440P_60HZ
                  : enTiming == E_MHAL_HDMITX_RES_3840X2160P_2997HZ ? E_HAL_HDMITX_RES_3840X2160P_2997HZ
                  : enTiming == E_MHAL_HDMITX_RES_1920X1080P_2398HZ ? E_HAL_HDMITX_RES_1920X1080P_2398HZ
                  : enTiming == E_MHAL_HDMITX_RES_800X600P_60HZ     ? E_HAL_HDMITX_RES_800X600P_60HZ
                                                                    : E_HAL_HDMITX_RES_MAX;

    return enHalTiming;
}

inline HalHdmitxAudioFreqType_e _DrvHdmitxIfTransAudioFreqToHal(MhalHdmitxAudioFreqType_e enAudioFreq)
{
    HalHdmitxAudioFreqType_e enHalAudioFreq;

    enHalAudioFreq = enAudioFreq == E_MHAL_HDMITX_AUDIO_FREQ_32K    ? E_HAL_HDMITX_AUDIO_FREQ_32K
                     : enAudioFreq == E_MHAL_HDMITX_AUDIO_FREQ_44K  ? E_HAL_HDMITX_AUDIO_FREQ_44K
                     : enAudioFreq == E_MHAL_HDMITX_AUDIO_FREQ_48K  ? E_HAL_HDMITX_AUDIO_FREQ_48K
                     : enAudioFreq == E_MHAL_HDMITX_AUDIO_FREQ_88K  ? E_HAL_HDMITX_AUDIO_FREQ_88K
                     : enAudioFreq == E_MHAL_HDMITX_AUDIO_FREQ_96K  ? E_HAL_HDMITX_AUDIO_FREQ_96K
                     : enAudioFreq == E_MHAL_HDMITX_AUDIO_FREQ_176K ? E_HAL_HDMITX_AUDIO_FREQ_176K
                     : enAudioFreq == E_MHAL_HDMITX_AUDIO_FREQ_192K ? E_HAL_HDMITX_AUDIO_FREQ_192K
                                                                    : E_HAL_HDMITX_AUDIO_FREQ_NO_SIG;

    return enHalAudioFreq;
}

inline HalHdmitxAudioChannelType_e _DrvHdmitxIfTransAudioChTohal(MhalHdmitxAudioChannelType_e enAudioCh)
{
    HalHdmitxAudioChannelType_e enHalAudioCh;

    enHalAudioCh = enAudioCh == E_MHAL_HDMITX_AUDIO_CH_2 ? E_HAL_HDMITX_AUDIO_CH_2 : E_HAL_HDMITX_AUDIO_CH_8;
    return enHalAudioCh;
}

inline HalHdmitxAudioCodingType_e _DrvHdmitxIfTransAudioCodingToHal(MhalHdmitxAudioCodingType_e enAudioCoding)
{
    HalHdmitxAudioCodingType_e enHalAudioCoding;

    enHalAudioCoding = enAudioCoding == E_MHAL_HDMITX_AUDIO_CODING_PCM ? E_HAL_HDMITX_AUDIO_CODING_PCM
                                                                       : E_HAL_HDMITX_AUDIO_CODING_NONPCM;
    return enHalAudioCoding;
}

inline HalHdmitxAudioSourceFormat_e _DrvHdmitxIfTransAudioSrcFmtToHal(MhalHdmitxAudioSourceFormat_e enAudioSrcFmt)
{
    HalHdmitxAudioSourceFormat_e enHalAudioSrcFmt;

    enHalAudioSrcFmt = enAudioSrcFmt == E_MHAL_HDMITX_AUDIO_FORMAT_PCM   ? E_HAL_HDMITX_AUDIO_FORMAT_PCM
                       : enAudioSrcFmt == E_MHAL_HDMITX_AUDIO_FORMAT_DSD ? E_HAL_HDMITX_AUDIO_FORMAT_DSD
                       : enAudioSrcFmt == E_MHAL_HDMITX_AUDIO_FORMAT_HBR ? E_HAL_HDMITX_AUDIO_FORMAT_HBR
                                                                         : E_HAL_HDMITX_AUDIO_FORMAT_NA;

    return enHalAudioSrcFmt;
}

inline HalHdmitxSinkInfoType_e _DrvHdmitxIfTransSinkInfoTypeToHal(MhalHdmitxSinkInfoType_e enSinkType)
{
    HalHdmitxSinkInfoType_e enType;

    enType = enSinkType == E_MHAL_HDMITX_SINK_INFO_EDID_DATA      ? E_HAL_HDMITX_SINK_INFO_EDID_DATA
             : enSinkType == E_MHAL_HDMITX_SINK_INFO_HDMI_SUPPORT ? E_HAL_HDMITX_SINK_INFO_HDMI_SUPPORT
             : enSinkType == E_MHAL_HDMITX_SINK_INFO_COLOR_FORMAT ? E_HAL_HDMITX_SINK_INFO_COLOR_FORMAT
             : enSinkType == E_MHAL_HDMITX_SINK_INFO_HPD_STATUS   ? E_HAL_HDMITX_SINK_INFO_HPD_STATUS
                                                                  : E_HAL_HDMITX_SINK_INFO_NUM;

    return enType;
}

HalHdmitxMuteType_e _DrvHdmitxIfTransMuteTypeToHal(MhalHdmitxMuteType_e enMute)
{
    HalHdmitxMuteType_e enHalMute = E_HAL_HDMITX_MUTE_NONE;

    if (enMute & E_MHAL_HDMITX_MUTE_AUDIO)
    {
        enHalMute |= E_HAL_HDMITX_MUTE_AUDIO;
    }

    if (enMute & E_MHAL_HDMITX_MUTE_VIDEO)
    {
        enHalMute |= E_HAL_HDMITX_MUTE_VIDEO;
    }

    if (enMute & E_MHAL_HDMITX_MUTE_AVMUTE)
    {
        enHalMute |= E_HAL_HDMITX_MUTE_AVMUTE;
    }

    return enHalMute;
}

inline bool _DrvHdmitxIfTransInfoFrameToHal(MhalHdmitxInfoFrameConfig_t *pstMhalCfg, HalHdmitxInfoFrameConfig_t *pstHalCfg)
{
    bool bRet = 1;

    pstHalCfg->enType = pstMhalCfg->enType == E_MHAL_HDMITX_INFOFRAM_TYPE_AVI     ? E_HAL_HDMITX_INFOFRAM_TYPE_AVI
                        : pstMhalCfg->enType == E_MHAL_HDMITX_INFOFRAM_TYPE_SPD   ? E_HAL_HDMITX_INFOFRAM_TYPE_SPD
                        : pstMhalCfg->enType == E_MHAL_HDMITX_INFOFRAM_TYPE_AUDIO ? E_HAL_HDMITX_INFOFRAM_TYPE_AUDIO
                                                                                  : E_HAL_HDMITX_INFOFRAM_TYPE_MAX;
    pstHalCfg->bEn = pstMhalCfg->bEn;

    if (pstMhalCfg->enType == E_MHAL_HDMITX_INFOFRAM_TYPE_AVI)
    {
        pstHalCfg->u8DataLen = DRV_HDMITX_IF_AVI_INFOFRAME_DATA_SIZE;
        bRet = __DrvHdmitxIfTransAviInfoFrame(&pstMhalCfg->stInfoFrame.stAviInfoFrame, pstHalCfg->au8Data);
    }
    else if (pstMhalCfg->enType == E_MHAL_HDMITX_INFOFRAM_TYPE_SPD)
    {
        pstHalCfg->u8DataLen = DRV_HDMITX_IF_SPD_INFOFRAME_DATA_SIZE;
        bRet = __DrvHdmitxIfTransSpdInfoFrame(&pstMhalCfg->stInfoFrame.stSpdInfoFrame, pstHalCfg->au8Data);
    }
    else if (pstMhalCfg->enType == E_MHAL_HDMITX_INFOFRAM_TYPE_AUDIO)
    {
        pstHalCfg->u8DataLen = DRV_HDMITX_IF_AUD_INFOFRAME_DATA_SIZE;
        bRet = __DrvHdmixIfTransAudioInfoFrame(&pstMhalCfg->stInfoFrame.stAudInfoFrame, pstHalCfg->au8Data);
    }
    else
    {
        bRet = 0;
        HDMITX_ERR("%s %d, Unknown InforFrame Type %d\n", __FUNCTION__, 512, pstMhalCfg->enType);
    }

    return bRet;
}

inline bool _DrvHdmitxIfSetClkOn(void *pCtx)
{
    bool                  bRet                                = 1;
    DrvHdmitxCtxConfig_t *pstHdmitxCtxCfg                     = (DrvHdmitxCtxConfig_t *)pCtx;
    u32                   au32ClkRate[HAL_HDMITX_CLK_NUM]     = HAL_HDMITX_CLK_RATE_SETTING;
    bool                  abClkEn[HAL_HDMITX_CLK_NUM]         = HAL_HDMITX_CLK_ON_SETTING;
    u32                   au32CurClkRate[HAL_HDMITX_CLK_NUM];
    bool                  abCurClkEn[HAL_HDMITX_CLK_NUM];

    DrvHdmitxIfGetClk(pstHdmitxCtxCfg, abCurClkEn, au32CurClkRate, HAL_HDMITX_CLK_NUM);
    if (DrvHdmitxOsSetClkOn(abCurClkEn, au32ClkRate, HAL_HDMITX_CLK_NUM) != 0)
    {
        if (DrvHdmitxIfSetClk(pstHdmitxCtxCfg, abClkEn, au32ClkRate, HAL_HDMITX_CLK_NUM) != E_MHAL_HDMITX_RET_SUCCESS)
        {
            bRet = 0;
            HDMITX_ERR("%s %d:: SetClk Fail\n", __FUNCTION__, 536);
        }
    }
    return bRet;
}

inline bool _DrvHdmitxIfSetClkOff(void *pCtx)
{
    bool                  bRet                                = 1;
    DrvHdmitxCtxConfig_t *pstHdmitxCtxCfg                     = (DrvHdmitxCtxConfig_t *)pCtx;
    u32                   au32ClkRate[HAL_HDMITX_CLK_NUM]     = HAL_HDMITX_CLK_RATE_SETTING;
    bool                  abClkEn[HAL_HDMITX_CLK_NUM]         = HAL_HDMITX_CLK_OFF_SETTING;
    u32                   au32CurClkRate[HAL_HDMITX_CLK_NUM];
    bool                  abCurClkEn[HAL_HDMITX_CLK_NUM];

    DrvHdmitxIfGetClk(pstHdmitxCtxCfg, abCurClkEn, au32CurClkRate, HAL_HDMITX_CLK_NUM);

    if (DrvHdmitxOsSetClkOff(abCurClkEn, au32ClkRate, HAL_HDMITX_CLK_NUM) != 0)
    {
        if (DrvHdmitxIfSetClk(pstHdmitxCtxCfg, abClkEn, au32ClkRate, HAL_HDMITX_CLK_NUM) != E_MHAL_HDMITX_RET_SUCCESS)
        {
            bRet = 0;
            HDMITX_ERR("%s %d:: SetClk Fail\n", __FUNCTION__, 561);
        }
    }
    return bRet;
}

inline bool _DrvHdmitxIfExecuteQuery(void *pCtx, HalHdmitxQueryConfig_t *pstQueryCfg)
{
    bool bRet = 1;

    if (HalHdmitxIfQuery(pCtx, pstQueryCfg))
    {
        if (pstQueryCfg->stOutCfg.enQueryRet == E_HAL_HDMITX_QUERY_RET_OK
            || pstQueryCfg->stOutCfg.enQueryRet == E_HAL_HDMITX_QUERY_RET_NONEED)
        {
            if (pstQueryCfg->stOutCfg.pSetFunc)
            {
                pstQueryCfg->stOutCfg.pSetFunc(pCtx, pstQueryCfg->stInCfg.pInCfg);
            }
        }
        else
        {
            bRet = 0;
            HDMITX_ERR("%s %d, Query:%s, Ret:%s\n", __FUNCTION__, 586,
                       PARSING_HAL_QUERY_TYPE(pstQueryCfg->stInCfg.enQueryType),
                       PARSING_HAL_QUERY_RET(pstQueryCfg->stOutCfg.enQueryRet));
        }
    }
    else
    {
        bRet = 0;
        HDMITX_ERR("%s %d, Query Fail\n", __FUNCTION__, 595);
    }
    return bRet;
}

inline MhalHdmitxRet_e DrvHdmitxIfSetClk(void *pCtx, bool *pbEn, u32 *pu32ClkRate, u32 u32ClkNum)
{
    MhalHdmitxRet_e        enRet = E_MHAL_HDMITX_RET_SUCCESS;
    HalHdmitxQueryConfig_t stQueryCfg;
    HalHdmitxClkConfig_t   stHalClkCfg;

    if (sizeof(stHalClkCfg.u32Rate) != sizeof(u32) * u32ClkNum || sizeof(stHalClkCfg.bEn) != sizeof(bool) * u32ClkNum)
    {
        enRet = E_MHAL_HDMITX_RET_CFGERR;
        HDMITX_ERR("%s %d, Clk Num is not correct: Rate:%d != %d, En:%d != %d", __FUNCTION__, 614,
                   sizeof(stHalClkCfg.u32Rate), sizeof(u32) * u32ClkNum, sizeof(stHalClkCfg.bEn),
                   sizeof(bool) * u32ClkNum);
    }
    else
    {
        HalHdmitxIfInit();

        memset(&stQueryCfg, 0, sizeof(HalHdmitxQueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_HDMITX_QUERY_CLK_SET;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalHdmitxClkConfig_t);
        stQueryCfg.stInCfg.pInCfg      = &stHalClkCfg;

        stHalClkCfg.u32Num = u32ClkNum;
        memcpy(stHalClkCfg.u32Rate, pu32ClkRate, sizeof(u32) * u32ClkNum);
        memcpy(stHalClkCfg.bEn, pbEn, sizeof(bool) * u32ClkNum);

        if (_DrvHdmitxIfExecuteQuery(pCtx, &stQueryCfg) == 0)
        {
            enRet = E_MHAL_HDMITX_RET_ERR;
            HDMITX_ERR("%s %d, Set Clk Fail\n", __FUNCTION__, 635);
        }
    }
    return enRet;
}

inline MhalHdmitxRet_e DrvHdmitxIfGetClk(void *pCtx, bool *pbEn, u32 *pu32ClkRate, u32 u32ClkNum)
{
    MhalHdmitxRet_e        enRet = E_MHAL_HDMITX_RET_SUCCESS;
    HalHdmitxQueryConfig_t stQueryCfg;
    HalHdmitxClkConfig_t   stHalClkCfg;

    HalHdmitxIfInit();

    memset(&stQueryCfg, 0, sizeof(HalHdmitxQueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_HDMITX_QUERY_CLK_GET;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalHdmitxClkConfig_t);
    stQueryCfg.stInCfg.pInCfg      = &stHalClkCfg;

    stHalClkCfg.u32Num = u32ClkNum;

    if (_DrvHdmitxIfExecuteQuery(pCtx, &stQueryCfg))
    {
        if (stHalClkCfg.u32Num == u32ClkNum)
        {
            memcpy(pu32ClkRate, stHalClkCfg.u32Rate, sizeof(stHalClkCfg.u32Rate));
            memcpy(pbEn, stHalClkCfg.bEn, sizeof(stHalClkCfg.bEn));
        }
        else
        {
            enRet = E_MHAL_HDMITX_RET_CFGERR;
        }
    }
    else
    {
        enRet = E_MHAL_HDMITX_RET_ERR;
        HDMITX_ERR("%s %d, Get Clk Fail\n", __FUNCTION__, 673);
    }

    return enRet;
}

MhalHdmitxRet_e DrvHdmitxIfCreateInstance(void **pCtx, u32 u32Id)
{
    MhalHdmitxRet_e           enRet           = E_MHAL_HDMITX_RET_SUCCESS;
    DrvHdmitxCtxConfig_t *    pstHdmitxCtxCfg = NULL;
    DrvHdmitxCtxAllocConfig_t stHdmitxCtxAllcCfg;
    HalHdmitxQueryConfig_t    stQueryCfg;

    HDMITX_MSG(HDMITX_DBG_LEVEL_DRV_IF, "%s %d\n", __FUNCTION__, 686);

    DrvHdmitxCtxInit();
    HalHdmitxIfInit();

    stHdmitxCtxAllcCfg.s32CtxId = u32Id;

    if (DrvHdmitxCtxAllocate(&stHdmitxCtxAllcCfg, &pstHdmitxCtxCfg) == 0)
    {
        *pCtx = NULL;
        enRet = E_MHAL_HDMITX_RET_ERR;
        HDMITX_ERR("%s %d: Allocate Ctx Fail\n", __FUNCTION__, 697);
    }
    else
    {
        *pCtx = (void *)pstHdmitxCtxCfg;

        if (_DrvHdmitxIfSetClkOn(pstHdmitxCtxCfg))
        {
            memset(&stQueryCfg, 0, sizeof(HalHdmitxQueryConfig_t));
            stQueryCfg.stInCfg.enQueryType = E_HAL_HDMITX_QUERY_INIT;
            stQueryCfg.stInCfg.u32CfgSize  = 0;
            stQueryCfg.stInCfg.pInCfg      = NULL;
            if (_DrvHdmitxIfExecuteQuery((void *)pstHdmitxCtxCfg, &stQueryCfg) == 0)
            {
                enRet = E_MHAL_HDMITX_RET_ERR;
                HDMITX_ERR("%s %d:: Init Fail\n", __FUNCTION__, 712);
            }
        }
        else
        {
            enRet = E_MHAL_HDMITX_RET_ERR;
            HDMITX_ERR("%s %d:: SetClk Fail\n", __FUNCTION__, 718);
        }
    }
    return enRet;
}

MhalHdmitxRet_e DrvHdmitxIfGetInstance(void **pCtx, u32 u32Id)
{
    MhalHdmitxRet_e           enRet           = E_MHAL_HDMITX_RET_SUCCESS;
    DrvHdmitxCtxConfig_t *    pstHdmitxCtxCfg = NULL;
    DrvHdmitxCtxAllocConfig_t stHdmitxCtxAllcCfg;

    stHdmitxCtxAllcCfg.s32CtxId = u32Id;

    if (DrvHdmitxCtxGet(&stHdmitxCtxAllcCfg, &pstHdmitxCtxCfg))
    {
        *pCtx = (void *)pstHdmitxCtxCfg;
    }
    else
    {
        enRet = E_MHAL_HDMITX_RET_ERR;
        *pCtx = NULL;
        HDMITX_ERR("%s %d: Get Ctx Fail\n", __FUNCTION__, 744);
    }
    return enRet;
}

MhalHdmitxRet_e DrvHdmitxIfDestoryInstance(void *pCtx)
{
    MhalHdmitxRet_e        enRet = E_MHAL_HDMITX_RET_SUCCESS;
    HalHdmitxQueryConfig_t stQueryCfg;

    HDMITX_MSG(HDMITX_DBG_LEVEL_DRV_IF, "%s %d\n", __FUNCTION__, 754);

    memset(&stQueryCfg, 0, sizeof(HalHdmitxQueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_HDMITX_QUERY_DEINIT;
    stQueryCfg.stInCfg.u32CfgSize  = 0;
    stQueryCfg.stInCfg.pInCfg      = NULL;

    if (_DrvHdmitxIfExecuteQuery(pCtx, &stQueryCfg))
    {
        if (_DrvHdmitxIfSetClkOff(pCtx) == 0)
        {
            HDMITX_ERR("%s %d, Set Clk Off Fail\n", __FUNCTION__, 765);
            enRet = E_MHAL_HDMITX_RET_ERR;
        }

        if (DrvHdmitxCtxFree((DrvHdmitxCtxConfig_t *)pCtx) == 0)
        {
            HDMITX_ERR("%s %d, Ctx Free Fail\n", __FUNCTION__, 771);
            enRet = E_MHAL_HDMITX_RET_ERR;
        }
    }
    else
    {
        HDMITX_ERR("%s %d, destory instance Fail\n", __FUNCTION__, 777);
        enRet = E_MHAL_HDMITX_RET_ERR;
    }

    return enRet;
}

MhalHdmitxRet_e DrvHdmitxIfSetAttrBegin(void *pCtx)
{
    MhalHdmitxRet_e        enRet = E_MHAL_HDMITX_RET_SUCCESS;
    HalHdmitxQueryConfig_t stQueryCfg;

    HDMITX_MSG(HDMITX_DBG_LEVEL_DRV_IF, "%s %d\n", __FUNCTION__, 789);

    memset(&stQueryCfg, 0, sizeof(HalHdmitxQueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_HDMITX_QUERY_ATTR_BEGIN;
    stQueryCfg.stInCfg.u32CfgSize  = 0;
    stQueryCfg.stInCfg.pInCfg      = NULL;

    if (_DrvHdmitxIfExecuteQuery(pCtx, &stQueryCfg) == 0)
    {
        enRet = E_MHAL_HDMITX_RET_ERR;
        HDMITX_ERR("%s %d, Set Attr Begin Fail\n", __FUNCTION__, 799);
    }
    return enRet;
}

MhalHdmitxRet_e DrvHdmitxIfSetAttr(void *pCtx, MhalHdmitxAttrConfig_t *pstAttrCfg)
{
    MhalHdmitxRet_e        enRet = E_MHAL_HDMITX_RET_SUCCESS;
    HalHdmitxQueryConfig_t stQueryCfg;
    HalHdmitxAttrConfig_t  stHalAttrCfg;

    HDMITX_MSG(HDMITX_DBG_LEVEL_DRV_IF, "%s %d\n", __FUNCTION__, 810);

    memset(&stQueryCfg, 0, sizeof(HalHdmitxQueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_HDMITX_QUERY_ATTR;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalHdmitxAttrConfig_t);
    stQueryCfg.stInCfg.pInCfg      = &stHalAttrCfg;

    stHalAttrCfg.bVideoEn     = pstAttrCfg->bVideoEn;
    stHalAttrCfg.enInColor    = _DrvHdmitxIfTransColorTypeToHal(pstAttrCfg->enInColor);
    stHalAttrCfg.enOutColor   = _DrvHdmitxIfTransColorTypeToHal(pstAttrCfg->enOutColor);
    stHalAttrCfg.enColorDepth = _DrvHdmitxIfTransColorDepthToHal(pstAttrCfg->enColorDepth);
    stHalAttrCfg.enOutputMode = _DrvHdmitxIfTransOutpuModeToHal(pstAttrCfg->enOutputMode);
    stHalAttrCfg.enTiming     = _DrvHdmitxIfTransTimingResypeToHal(pstAttrCfg->enTiming);

    stHalAttrCfg.bAudioEn    = pstAttrCfg->bAudioEn;
    stHalAttrCfg.enAudioFreq = _DrvHdmitxIfTransAudioFreqToHal(pstAttrCfg->enAudioFreq);
    stHalAttrCfg.enAudioCh   = _DrvHdmitxIfTransAudioChTohal(pstAttrCfg->enAudioCh);
    stHalAttrCfg.enAudioCode = _DrvHdmitxIfTransAudioCodingToHal(pstAttrCfg->enAudioCode);
    stHalAttrCfg.enAudioFmt  = _DrvHdmitxIfTransAudioSrcFmtToHal(pstAttrCfg->enAudioFmt);

    if (_DrvHdmitxIfExecuteQuery(pCtx, &stQueryCfg) == 0)
    {
        enRet = E_MHAL_HDMITX_RET_ERR;
        HDMITX_ERR("%s %d, Set Attr Fail\n", __FUNCTION__, 833);
    }
    return enRet;
}

MhalHdmitxRet_e DrvHdmitxIfSetAttrEnd(void *pCtx)
{
    MhalHdmitxRet_e        enRet = E_MHAL_HDMITX_RET_SUCCESS;
    HalHdmitxQueryConfig_t stQueryCfg;

    HDMITX_MSG(HDMITX_DBG_LEVEL_DRV_IF, "%s %d\n", __FUNCTION__, 843);

    memset(&stQueryCfg, 0, sizeof(HalHdmitxQueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_HDMITX_QUERY_ATTR_END;
    stQueryCfg.stInCfg.u32CfgSize  = 0;
    stQueryCfg.stInCfg.pInCfg      = NULL;

    if (_DrvHdmitxIfExecuteQuery(pCtx, &stQueryCfg) == 0)
    {
        enRet = E_MHAL_HDMITX_RET_ERR;
        HDMITX_ERR("%s %d, Set Attr End Fail\n", __FUNCTION__, 853);
    }
    return enRet;
}

MhalHdmitxRet_e DrvHdmitxIfSetMute(void *pCtx, MhalHdmitxMuteConfig_t *pstMuteCfg)
{
    MhalHdmitxRet_e        enRet = E_MHAL_HDMITX_RET_SUCCESS;
    HalHdmitxQueryConfig_t stQueryCfg;
    HalHdmitxMuteConfig_t  stHalMuteCfg;

    HDMITX_MSG(HDMITX_DBG_LEVEL_DRV_IF, "%s %d\n", __FUNCTION__, 864);

    memset(&stQueryCfg, 0, sizeof(HalHdmitxQueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_HDMITX_QUERY_MUTE;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalHdmitxMuteConfig_t);
    stQueryCfg.stInCfg.pInCfg      = &stHalMuteCfg;

    stHalMuteCfg.bMute  = pstMuteCfg->bMute;
    stHalMuteCfg.enType = _DrvHdmitxIfTransMuteTypeToHal(pstMuteCfg->enType);

    if (_DrvHdmitxIfExecuteQuery(pCtx, &stQueryCfg) == 0)
    {
        enRet = E_MHAL_HDMITX_RET_ERR;
        HDMITX_ERR("%s %d, Set Mute Fail\n", __FUNCTION__, 877);
    }
    return enRet;
}

MhalHdmitxRet_e DrvHdmitxIfSetSignal(void *pCtx, MhalHdmitxSignalConfig_t *pstSignalCfg)
{
    MhalHdmitxRet_e         enRet = E_MHAL_HDMITX_RET_SUCCESS;
    HalHdmitxQueryConfig_t  stQueryCfg;
    HalHdmitxSignalConfig_t stHalSignalCfg;

    HDMITX_MSG(HDMITX_DBG_LEVEL_DRV_IF, "%s %d\n", __FUNCTION__, 888);

    memset(&stQueryCfg, 0, sizeof(HalHdmitxQueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_HDMITX_QUERY_SIGNAL;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalHdmitxSignalConfig_t);
    stQueryCfg.stInCfg.pInCfg      = &stHalSignalCfg;

    stHalSignalCfg.bEn = pstSignalCfg->bEn;

    if (_DrvHdmitxIfExecuteQuery(pCtx, &stQueryCfg) == 0)
    {
        enRet = E_MHAL_HDMITX_RET_ERR;
        HDMITX_ERR("%s %d, Set Signal Fail\n", __FUNCTION__, 900);
    }
    return enRet;
}

MhalHdmitxRet_e DrvHdmitxIfGetSinkInfo(void *pCtx, MhalHdmitxSinkInfoConfig_t *pstSinkInfoCfg)
{
    MhalHdmitxRet_e           enRet = E_MHAL_HDMITX_RET_SUCCESS;
    HalHdmitxQueryConfig_t    stQueryCfg;
    HalHdmitxSinkInfoConfig_t stHalSinkInfoCfg;

    HDMITX_MSG(HDMITX_DBG_LEVEL_DRV_IF, "%s %d, enType:%d \n", __FUNCTION__, 911, pstSinkInfoCfg->enType);

    memset(&stQueryCfg, 0, sizeof(HalHdmitxQueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_HDMITX_QUERY_SINK_INFO;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalHdmitxSinkInfoConfig_t);
    stQueryCfg.stInCfg.pInCfg      = &stHalSinkInfoCfg;

    memset(&stHalSinkInfoCfg, 0, sizeof(HalHdmitxSinkInfoConfig_t));

    stHalSinkInfoCfg.enType = _DrvHdmitxIfTransSinkInfoTypeToHal(pstSinkInfoCfg->enType);

    if (stHalSinkInfoCfg.enType == E_HAL_HDMITX_SINK_INFO_COLOR_FORMAT)
    {
        stHalSinkInfoCfg.stInfoUnit.stColoFmt.enTiming =
            _DrvHdmitxIfTransTimingResypeToHal(pstSinkInfoCfg->stInfoUnit.stColoFmt.enTiming);
    }
    else if (stHalSinkInfoCfg.enType == E_HAL_HDMITX_SINK_INFO_EDID_DATA)
    {
        stHalSinkInfoCfg.stInfoUnit.stEdidData.u8BlockId = pstSinkInfoCfg->stInfoUnit.stEdidData.u8BlockId;
    }

    if (_DrvHdmitxIfExecuteQuery(pCtx, &stQueryCfg) == 0)
    {
        enRet = E_MHAL_HDMITX_RET_ERR;
        HDMITX_ERR("%s %d, Get Sink Info Fail\n", __FUNCTION__, 936);
    }
    else
    {
        switch (pstSinkInfoCfg->enType)
        {
            case E_MHAL_HDMITX_SINK_INFO_EDID_DATA:
                memcpy(pstSinkInfoCfg->stInfoUnit.stEdidData.au8EdidData,
                       stHalSinkInfoCfg.stInfoUnit.stEdidData.au8EdidData, sizeof(u8) * 128);
                break;

            case E_MHAL_HDMITX_SINK_INFO_HDMI_SUPPORT:
                pstSinkInfoCfg->stInfoUnit.stSupportedHdmi.bSupported =
                    stHalSinkInfoCfg.stInfoUnit.stSupportedHdmi.bSupported;
                break;

            case E_MHAL_HDMITX_SINK_INFO_COLOR_FORMAT:

                pstSinkInfoCfg->stInfoUnit.stColoFmt.enColor = 0;
                if (stHalSinkInfoCfg.stInfoUnit.stColoFmt.enColor & E_HAL_HDMITX_COLOR_RGB444)
                {
                    pstSinkInfoCfg->stInfoUnit.stColoFmt.enColor |= E_MHAL_HDMITX_COLOR_RGB444;
                }

                if (stHalSinkInfoCfg.stInfoUnit.stColoFmt.enColor & E_HAL_HDMITX_COLOR_YUV444)
                {
                    pstSinkInfoCfg->stInfoUnit.stColoFmt.enColor |= E_MHAL_HDMITX_COLOR_YUV444;
                }

                if (stHalSinkInfoCfg.stInfoUnit.stColoFmt.enColor & E_HAL_HDMITX_COLOR_YUV422)
                {
                    pstSinkInfoCfg->stInfoUnit.stColoFmt.enColor |= E_MHAL_HDMITX_COLOR_YUV422;
                }

                if (stHalSinkInfoCfg.stInfoUnit.stColoFmt.enColor & E_HAL_HDMITX_COLOR_YUV420)
                {
                    pstSinkInfoCfg->stInfoUnit.stColoFmt.enColor |= E_MHAL_HDMITX_COLOR_YUV420;
                }
                break;

            case E_MHAL_HDMITX_SINK_INFO_HPD_STATUS:
                pstSinkInfoCfg->stInfoUnit.stHpdStatus.bHpd = stHalSinkInfoCfg.stInfoUnit.stHpdStatus.bHpd;
                break;

            default:
                enRet = E_MHAL_HDMITX_RET_CFGERR;
                HDMITX_ERR("%s %d, Unknown Type: %d\n", __FUNCTION__, 981, pstSinkInfoCfg->enType);
                break;
        }
    }
    return enRet;
}

MhalHdmitxRet_e DrvHdmitxIfSetInfoFrame(void *pCtx, MhalHdmitxInfoFrameConfig_t *pstInfoFrameCfg)
{
    MhalHdmitxRet_e            enRet = E_MHAL_HDMITX_RET_SUCCESS;
    HalHdmitxQueryConfig_t     stQueryCfg;
    HalHdmitxInfoFrameConfig_t stInfoFrameCfg;

    HDMITX_MSG(HDMITX_DBG_LEVEL_DRV_IF, "%s %d, enType:%d En:%d\n", __FUNCTION__, 994, pstInfoFrameCfg->enType,
               pstInfoFrameCfg->bEn);

    memset(&stQueryCfg, 0, sizeof(HalHdmitxQueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_HDMITX_QUERY_INFO_FRAME;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalHdmitxInfoFrameConfig_t);
    stQueryCfg.stInCfg.pInCfg      = &stInfoFrameCfg;

    memset(&stInfoFrameCfg, 0, sizeof(HalHdmitxInfoFrameConfig_t));
    if (_DrvHdmitxIfTransInfoFrameToHal(pstInfoFrameCfg, &stInfoFrameCfg))
    {
        if (_DrvHdmitxIfExecuteQuery(pCtx, &stQueryCfg) == 0)
        {
            enRet = E_MHAL_HDMITX_RET_ERR;
            HDMITX_ERR("%s %d, Get Sink Info Fail\n", __FUNCTION__, 1009);
        }
    }
    else
    {
        enRet = E_MHAL_HDMITX_RET_CFGERR;
        HDMITX_ERR("%s %d, Param Err \n", __FUNCTION__, 1015);
    }

    return enRet;
}

MhalHdmitxRet_e DrvHdmitxIfSetAnalogDrvCur(void *pCtx, MhalHdmitxAnaloDrvCurConfig_t *pstDrvCurCfg)
{
    MhalHdmitxRet_e              enRet = E_MHAL_HDMITX_RET_SUCCESS;
    HalHdmitxAnaloDrvCurConfig_t stAnalogDrvCurCfg;
    HalHdmitxQueryConfig_t       stQueryCfg;

    HDMITX_MSG(HDMITX_DBG_LEVEL_DRV_IF, "%s %d\n", __FUNCTION__, 1027);

    memset(&stQueryCfg, 0, sizeof(HalHdmitxQueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_HDMITX_QUERY_ANALOG_DRV_CUR;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalHdmitxAnaloDrvCurConfig_t);
    stQueryCfg.stInCfg.pInCfg      = &stAnalogDrvCurCfg;

    stAnalogDrvCurCfg.u8DrvCurTap1Ch0 = pstDrvCurCfg->u8DrvCurTap1Ch0;
    stAnalogDrvCurCfg.u8DrvCurTap1Ch1 = pstDrvCurCfg->u8DrvCurTap1Ch1;
    stAnalogDrvCurCfg.u8DrvCurTap1Ch2 = pstDrvCurCfg->u8DrvCurTap1Ch2;
    stAnalogDrvCurCfg.u8DrvCurTap1Ch3 = pstDrvCurCfg->u8DrvCurTap1Ch3;

    stAnalogDrvCurCfg.u8DrvCurTap2Ch0 = pstDrvCurCfg->u8DrvCurTap2Ch0;
    stAnalogDrvCurCfg.u8DrvCurTap2Ch1 = pstDrvCurCfg->u8DrvCurTap2Ch1;
    stAnalogDrvCurCfg.u8DrvCurTap2Ch2 = pstDrvCurCfg->u8DrvCurTap2Ch2;
    stAnalogDrvCurCfg.u8DrvCurTap2Ch3 = pstDrvCurCfg->u8DrvCurTap2Ch3;

    stAnalogDrvCurCfg.u8DrvCurPdRtermCh     = pstDrvCurCfg->u8DrvCurPdRtermCh;
    stAnalogDrvCurCfg.u8DrvCurPdLdoPreDrvCh = pstDrvCurCfg->u8DrvCurPdLdoPreDrvCh;
    stAnalogDrvCurCfg.u8DrvCurPdLdoMuxCh    = pstDrvCurCfg->u8DrvCurPdLdoMuxCh;

    if (_DrvHdmitxIfExecuteQuery(pCtx, &stQueryCfg) == 0)
    {
        enRet = E_MHAL_HDMITX_RET_ERR;
        HDMITX_ERR("%s %d, Set AnalogDrvCur Fail\n", __FUNCTION__, 1051);
    }

    return enRet;
}

MhalHdmitxRet_e DrvHdmitxIfSetDebugLevel(void *pCtx, u32 u32DbgLevel)
{
    MhalHdmitxRet_e        enRet = E_MHAL_HDMITX_RET_SUCCESS;
    HalHdmitxQueryConfig_t stQueryCfg;

    HDMITX_MSG(HDMITX_DBG_LEVEL_DRV_IF, "%s %d\n", __FUNCTION__, 1062);

    HalHdmitxIfInit();

    if (pCtx)
    {
        memset(&stQueryCfg, 0, sizeof(HalHdmitxQueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_HDMITX_QUERY_DEBUG_LEVEL;
        stQueryCfg.stInCfg.u32CfgSize  = sizeof(u32);
        stQueryCfg.stInCfg.pInCfg      = &u32DbgLevel;

        if (_DrvHdmitxIfExecuteQuery(pCtx, &stQueryCfg) == 0)
        {
            enRet = E_MHAL_HDMITX_RET_ERR;
            HDMITX_ERR("%s %d, Set AnalogDrvCur Fail\n", __FUNCTION__, 1076);
        }
    }

    _gu32HdmitxDbgLevel = u32DbgLevel;

    return enRet;
}

MhalHdmitxRet_e DrvHdmitxIfSetHpdConfig(void *pCtx, MhalHdmitxHpdConfig_t *pstHpdCfg)
{
    MhalHdmitxRet_e        enRet = E_MHAL_HDMITX_RET_SUCCESS;
    HalHdmitxHpdConfig_t   stHpdCfg;
    HalHdmitxQueryConfig_t stQueryCfg;

    HDMITX_MSG(HDMITX_DBG_LEVEL_DRV_IF, "%s %d\n", __FUNCTION__, 1092);

    memset(&stQueryCfg, 0, sizeof(HalHdmitxQueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_HDMITX_QUERY_HPD;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalHdmitxHpdConfig_t);
    stQueryCfg.stInCfg.pInCfg      = &stHpdCfg;

    stHpdCfg.u8GpioNum = pstHpdCfg->u8GpioNum;

    if (_DrvHdmitxIfExecuteQuery(pCtx, &stQueryCfg) == 0)
    {
        enRet = E_MHAL_HDMITX_RET_ERR;
        HDMITX_ERR("%s %d, Set HPD Fail\n", __FUNCTION__, 1104);
    }
    return enRet;
}
