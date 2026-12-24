#ifndef _HDMI_IOCTL_H_
#define _HDMI_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_hdmi_datatype.h"

typedef struct MI_HDMI_SetAttr_s
{
    MI_HDMI_DeviceId_e eHdmi;
    MI_HDMI_Attr_t stAttr;
} MI_HDMI_SetAttr_t;

typedef struct MI_HDMI_GetAttr_s
{
    MI_HDMI_DeviceId_e eHdmi;
    MI_HDMI_Attr_t stAttr;
} MI_HDMI_GetAttr_t;

typedef struct MI_HDMI_SetAvMute_s
{
    MI_HDMI_DeviceId_e eHdmi;
    MI_BOOL bAvMute;
} MI_HDMI_SetAvMute_t;

typedef struct MI_HDMI_FroceGetEdid_s
{
    MI_HDMI_DeviceId_e eHdmi;
    MI_HDMI_Edid_t stEdidData;
} MI_HDMI_FroceGetEdid_t;

typedef struct MI_HDMI_SetInfoFrame_s
{
    MI_HDMI_DeviceId_e eHdmi;
    MI_HDMI_InfoFrame_t stInfoFrame;
} MI_HDMI_SetInfoFrame_t;

typedef struct MI_HDMI_GetInfoFrame_s
{
    MI_HDMI_DeviceId_e eHdmi;
    MI_HDMI_InfoFrameType_e eInfoFrameType;
    MI_HDMI_InfoFrame_t stInfoFrame;
} MI_HDMI_GetInfoFrame_t;

typedef struct MI_HDMI_SetAnalogDrvCurrent_s
{
    MI_HDMI_DeviceId_e eHdmi;
    MI_HDMI_AnalogDrvCurrent_t stAnalogDrvCurrent;
} MI_HDMI_SetAnalogDrvCurrent_t;

typedef struct MI_HDMI_IsSupportTiming_s
{
    MI_HDMI_DeviceId_e eHdmi;
    MI_HDMI_TimingType_e eTiming;
    MI_BOOL bSupport;
} MI_HDMI_IsSupportTiming_t;

#endif
