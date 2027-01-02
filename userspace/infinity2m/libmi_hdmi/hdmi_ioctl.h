#ifndef _HDMI_IOCTL_H_
#define _HDMI_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_hdmi_datatype.h"

enum
{
    E_MI_HDMI_CMD_INIT,
    E_MI_HDMI_CMD_DEINIT,
    E_MI_HDMI_CMD_OPEN,
    E_MI_HDMI_CMD_CLOSE,
    E_MI_HDMI_CMD_SET_ATTR,
    E_MI_HDMI_CMD_GET_ATTR,
    E_MI_HDMI_CMD_START,
    E_MI_HDMI_CMD_STOP,
    E_MI_HDMI_CMD_SET_AV_MUTE,
    E_MI_HDMI_CMD_FROCE_GET_EDID,
    E_MI_HDMI_CMD_SET_INFO_FRAME,
    E_MI_HDMI_CMD_GET_INFO_FRAME,
    E_MI_HDMI_CMD_SET_ANALOG_DRVCUR,
    E_MI_HDMI_CMD_IS_SUPPORT_TIMING,
    E_MI_HDMI_CMD_MAX,
};

struct MI_HDMI_SetAttr_s
{
    MI_HDMI_DeviceId_e eHdmi;
    MI_HDMI_Attr_t stAttr;
};

typedef struct MI_HDMI_SetAttr_s MI_HDMI_SetAttr_t;

struct MI_HDMI_GetAttr_s
{
    MI_HDMI_DeviceId_e eHdmi;
    MI_HDMI_Attr_t stAttr;
};

typedef struct MI_HDMI_GetAttr_s MI_HDMI_GetAttr_t;

struct MI_HDMI_SetAvMute_s
{
    MI_HDMI_DeviceId_e eHdmi;
    MI_BOOL bAvMute;
};

typedef struct MI_HDMI_SetAvMute_s MI_HDMI_SetAvMute_t;

struct MI_HDMI_FroceGetEdid_s
{
    MI_HDMI_DeviceId_e eHdmi;
    MI_HDMI_Edid_t stEdidData;
};

typedef struct MI_HDMI_FroceGetEdid_s MI_HDMI_FroceGetEdid_t;

struct MI_HDMI_SetInfoFrame_s
{
    MI_HDMI_DeviceId_e eHdmi;
    MI_HDMI_InfoFrame_t stInfoFrame;
};

typedef struct MI_HDMI_SetInfoFrame_s MI_HDMI_SetInfoFrame_t;

struct MI_HDMI_GetInfoFrame_s
{
    MI_HDMI_DeviceId_e eHdmi;
    MI_HDMI_InfoFrameType_e eInfoFrameType;
    MI_HDMI_InfoFrame_t stInfoFrame;
};

typedef struct MI_HDMI_GetInfoFrame_s MI_HDMI_GetInfoFrame_t;

struct MI_HDMI_SetAnalogDrvCurrent_s
{
    MI_HDMI_DeviceId_e eHdmi;
    MI_HDMI_AnalogDrvCurrent_t stAnalogDrvCurrent;
};

typedef struct MI_HDMI_SetAnalogDrvCurrent_s MI_HDMI_SetAnalogDrvCurrent_t;

struct MI_HDMI_IsSupportTiming_s
{
    MI_HDMI_DeviceId_e eHdmi;
    MI_HDMI_TimingType_e eTiming;
    MI_BOOL bSupport;
};

typedef struct MI_HDMI_IsSupportTiming_s MI_HDMI_IsSupportTiming_t;

#define MI_HDMI_IOCTL_MAGIC 'i'
#define MI_HDMI_INIT _IO(MI_HDMI_IOCTL_MAGIC, E_MI_HDMI_CMD_INIT)
#define MI_HDMI_DEINIT _IO(MI_HDMI_IOCTL_MAGIC, E_MI_HDMI_CMD_DEINIT)
#define MI_HDMI_OPEN _IOW(MI_HDMI_IOCTL_MAGIC, E_MI_HDMI_CMD_OPEN, MI_HDMI_DeviceId_e)
#define MI_HDMI_CLOSE _IOW(MI_HDMI_IOCTL_MAGIC, E_MI_HDMI_CMD_CLOSE, MI_HDMI_DeviceId_e)
#define MI_HDMI_SET_ATTR _IOW(MI_HDMI_IOCTL_MAGIC, E_MI_HDMI_CMD_SET_ATTR, MI_HDMI_SetAttr_t)
#define MI_HDMI_GET_ATTR _IOWR(MI_HDMI_IOCTL_MAGIC, E_MI_HDMI_CMD_GET_ATTR, MI_HDMI_GetAttr_t)
#define MI_HDMI_START _IOW(MI_HDMI_IOCTL_MAGIC, E_MI_HDMI_CMD_START, MI_HDMI_DeviceId_e)
#define MI_HDMI_STOP _IOW(MI_HDMI_IOCTL_MAGIC, E_MI_HDMI_CMD_STOP, MI_HDMI_DeviceId_e)
#define MI_HDMI_SET_AV_MUTE _IOW(MI_HDMI_IOCTL_MAGIC, E_MI_HDMI_CMD_SET_AV_MUTE, MI_HDMI_SetAvMute_t)
#define MI_HDMI_FROCE_GET_EDID _IOWR(MI_HDMI_IOCTL_MAGIC, E_MI_HDMI_CMD_FROCE_GET_EDID, MI_HDMI_FroceGetEdid_t)
#define MI_HDMI_SET_INFO_FRAME _IOW(MI_HDMI_IOCTL_MAGIC, E_MI_HDMI_CMD_SET_INFO_FRAME, MI_HDMI_SetInfoFrame_t)
#define MI_HDMI_GET_INFO_FRAME _IOWR(MI_HDMI_IOCTL_MAGIC, E_MI_HDMI_CMD_GET_INFO_FRAME, MI_HDMI_GetInfoFrame_t)
#define MI_HDMI_SET_ANALOG_DRVCUR _IOW(MI_HDMI_IOCTL_MAGIC, E_MI_HDMI_CMD_SET_ANALOG_DRVCUR, MI_HDMI_SetAnalogDrvCurrent_t)
#define MI_HDMI_IS_SUPPORT_TIMING _IOWR(MI_HDMI_IOCTL_MAGIC, E_MI_HDMI_CMD_IS_SUPPORT_TIMING, MI_HDMI_IsSupportTiming_t)

_Static_assert(sizeof(MI_HDMI_SetAttr_t) == 48, "MI_HDMI_SetAttr_t");
_Static_assert(sizeof(MI_HDMI_GetAttr_t) == 48, "MI_HDMI_GetAttr_t");
_Static_assert(sizeof(MI_HDMI_SetAvMute_t) == 8, "MI_HDMI_SetAvMute_t");
_Static_assert(sizeof(MI_HDMI_FroceGetEdid_t) == 524, "MI_HDMI_FroceGetEdid_t");
_Static_assert(sizeof(MI_HDMI_SetInfoFrame_t) == 44, "MI_HDMI_SetInfoFrame_t");
_Static_assert(sizeof(MI_HDMI_GetInfoFrame_t) == 48, "MI_HDMI_GetInfoFrame_t");
_Static_assert(sizeof(MI_HDMI_SetAnalogDrvCurrent_t) == 12, "MI_HDMI_SetAnalogDrvCurrent_t");
_Static_assert(sizeof(MI_HDMI_IsSupportTiming_t) == 12, "MI_HDMI_IsSupportTiming_t");

#endif
