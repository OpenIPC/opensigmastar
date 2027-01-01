#include <linux/stddef.h>

#include "mi_hdmi_datatype.h"
#include "hdmi_ioctl.h"

/* sizes and offsets of SigmaStar's modules of 2022/2023 */
#define CHECK_SIZE(t, n) _Static_assert(sizeof(t) == (n), #t)
#define CHECK_OFF(t, m, n) _Static_assert(offsetof(t, m) == (n), #t "." #m)

CHECK_SIZE(MI_HDMI_Attr_t, 0x2c);
CHECK_OFF(MI_HDMI_Attr_t, stVideoAttr.eTimingType, 0x08);
CHECK_OFF(MI_HDMI_Attr_t, stVideoAttr.eOutputMode, 0x0c);
CHECK_OFF(MI_HDMI_Attr_t, stVideoAttr.eColorType, 0x10);
CHECK_OFF(MI_HDMI_Attr_t, stVideoAttr.eDeepColorMode, 0x14);
CHECK_OFF(MI_HDMI_Attr_t, stAudioAttr.bEnableAudio, 0x18);
CHECK_OFF(MI_HDMI_Attr_t, stAudioAttr.bIsMultiChannel, 0x19);
CHECK_OFF(MI_HDMI_Attr_t, stAudioAttr.eSampleRate, 0x1c);
CHECK_OFF(MI_HDMI_Attr_t, stAudioAttr.eBitDepth, 0x20);
CHECK_OFF(MI_HDMI_Attr_t, stAudioAttr.eCodeType, 0x24);
CHECK_OFF(MI_HDMI_Attr_t, stEnInfoFrame, 0x28);
CHECK_SIZE(MI_HDMI_Edid_t, 0x208);
CHECK_SIZE(MI_HDMI_InfoFrame_t, 0x28);
CHECK_SIZE(MI_HDMI_AviInfoFrameVer_t, 0x24);
CHECK_OFF(MI_HDMI_AviInfoFrameVer_t, eTimingType, 0x14);
CHECK_OFF(MI_HDMI_AviInfoFrameVer_t, eAspectRatio, 0x20);
CHECK_SIZE(MI_HDMI_AudInfoFrameVer_t, 0x0c);
CHECK_SIZE(MI_HDMI_SpdInfoFrame_t, 0x18);
CHECK_SIZE(MI_HDMI_AnalogDrvCurrent_t, 8);
CHECK_SIZE(MI_HDMI_AnalogDrvCurrentPd_t, 11);
CHECK_SIZE(MI_HDMI_SetAttr_t, 0x30);
CHECK_OFF(MI_HDMI_SetAvMute_t, bAvMute, 4);
CHECK_OFF(MI_HDMI_ForceGetEdid_t, stEdidData, 4);
CHECK_OFF(MI_HDMI_SetInfoFrame_t, stInfoFrame, 4);
CHECK_OFF(MI_HDMI_GetInfoFrame_t, stInfoFrame, 8);
CHECK_SIZE(MI_HDMI_SetAnalogDrvCurrent_t, 16);
CHECK_OFF(MI_HDMI_IsSupportTiming_t, bSupport, 8);
