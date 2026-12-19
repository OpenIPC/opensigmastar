#ifndef _DISP_IOCTL_H_
#define _DISP_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_disp_datatype.h"

enum
{
    E_MI_DISP_CMD_ENABLE,
    E_MI_DISP_CMD_DISABLE,
    E_MI_DISP_CMD_SET_PUB_ATTR,
    E_MI_DISP_CMD_GET_PUB_ATTR,
    E_MI_DISP_CMD_DEVICE_ATTACH,
    E_MI_DISP_CMD_DEVICE_DETACH,
    E_MI_DISP_CMD_ENABLE_VIDEO_LAYER,
    E_MI_DISP_CMD_DISABLE_VIDEO_LAYER,
    E_MI_DISP_CMD_SET_VIDEO_LAYER_ATTR,
    E_MI_DISP_CMD_GET_VIDEO_LAYER_ATTR,
    E_MI_DISP_CMD_BIND_VIDEO_LAYER,
    E_MI_DISP_CMD_UN_BIND_VIDEO_LAYER,
    E_MI_DISP_CMD_GET_VIDEO_LAYER_PRIORITY,
    E_MI_DISP_CMD_SET_PLAY_TOLERATION,
    E_MI_DISP_CMD_GET_PLAY_TOLERATION,
    E_MI_DISP_CMD_GET_OUTPUTTIMING,
    E_MI_DISP_CMD_GET_SCREEN_FRAME,
    E_MI_DISP_CMD_RELEASE_SCREEN_FRAME,
    E_MI_DISP_CMD_SET_VIDEO_LAYER_ATTR_BEGIN,
    E_MI_DISP_CMD_SET_VIDEO_LAYER_ATTR_END,
    E_MI_DISP_CMD_SET_INPUT_PORT_ATTR,
    E_MI_DISP_CMD_GET_INPUT_PORT_ATTR,
    E_MI_DISP_CMD_ENABLE_INPUT_PORT,
    E_MI_DISP_CMD_DISABLE_INPUT_PORT,
    E_MI_DISP_CMD_SET_INPUT_PORT_DISP_POS,
    E_MI_DISP_CMD_GET_INPUT_PORT_DISP_POS,
    E_MI_DISP_CMD_PAUSE_INPUT_PORT,
    E_MI_DISP_CMD_RESUME_INPUT_PORT,
    E_MI_DISP_CMD_STEP_INPUT_PORT,
    E_MI_DISP_CMD_SHOW_INPUT_PORT,
    E_MI_DISP_CMD_HIDE_INPUT_PORT,
    E_MI_DISP_CMD_SET_INPUT_PORT_SYNC_MODE,
    E_MI_DISP_CMD_QUERY_INPUT_PORT_STAT,
    E_MI_DISP_CMD_SET_ZOOM_WINDOW,
    E_MI_DISP_CMD_GET_VGA_PARAM,
    E_MI_DISP_CMD_SET_VGA_PARAM,
    E_MI_DISP_CMD_GET_HDMI_PARAM,
    E_MI_DISP_CMD_SET_HDMI_PARAM,
    E_MI_DISP_CMD_GET_LCD_PARAM,
    E_MI_DISP_CMD_SET_LCD_PARAM,
    E_MI_DISP_CMD_GET_CVBS_PARAM,
    E_MI_DISP_CMD_SET_CVBS_PARAM,
    E_MI_DISP_CMD_CLEAR_INPORT_BUFFER,
    E_MI_DISP_CMD_SET_VIDEO_LAYER_ROTATE_MODE,
    E_MI_DISP_CMD_SET_COLOR_TEMPERATURE,
    E_MI_DISP_CMD_GET_COLOR_TEMPERATURE,
    E_MI_DISP_CMD_SET_GAMMA_PARAM,
    E_MI_DISP_CMD_SET_WBC_SOURCE,
    E_MI_DISP_CMD_GET_WBC_SOURCE,
    E_MI_DISP_CMD_SET_WBC_ATTR,
    E_MI_DISP_CMD_GET_WBC_ATTR,
    E_MI_DISP_CMD_WBC_ENABLE,
    E_MI_DISP_CMD_WBC_DISABLE,
    E_MI_DISP_CMD_MAX,
};

struct MI_DISP_SetWbcSource_s
{
    MI_DISP_WBC DispWbc;
    MI_DISP_WBC_Source_t stWbcSource;
};

typedef struct MI_DISP_SetWbcSource_s MI_DISP_SetWbcSource_t;

struct MI_DISP_GetWbcSource_s
{
    MI_DISP_WBC DispWbc;
    MI_DISP_WBC_Source_t stWbcSource;
};

typedef struct MI_DISP_GetWbcSource_s MI_DISP_GetWbcSource_t;

struct MI_DISP_SetWbcAttr_s
{
    MI_DISP_WBC DispWbc;
    MI_DISP_WBC_Attr_t stWbcAttr;
};

typedef struct MI_DISP_SetWbcAttr_s MI_DISP_SetWbcAttr_t;

struct MI_DISP_GetWbcAttr_s
{
    MI_DISP_WBC DispWbc;
    MI_DISP_WBC_Attr_t stWbcAttr;
};

typedef struct MI_DISP_GetWbcAttr_s MI_DISP_GetWbcAttr_t;

struct MI_DISP_SetPubAttr_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_PubAttr_t stPubAttr;
};

typedef struct MI_DISP_SetPubAttr_s MI_DISP_SetPubAttr_t;

struct MI_DISP_GetPubAttr_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_PubAttr_t stPubAttr;
};

typedef struct MI_DISP_GetPubAttr_s MI_DISP_GetPubAttr_t;

struct MI_DISP_DeviceAttach_s
{
    MI_DISP_DEV DispSrcDev;
    MI_DISP_DEV DispDstDev;
    MI_DISP_DevAttachAttr_t stDevAttachAttr;
};

typedef struct MI_DISP_DeviceAttach_s MI_DISP_DeviceAttach_t;

struct MI_DISP_DeviceDetach_s
{
    MI_DISP_DEV DispSrcDev;
    MI_DISP_DEV DispDstDev;
};

typedef struct MI_DISP_DeviceDetach_s MI_DISP_DeviceDetach_t;

struct MI_DISP_SetVideoLayerAttr_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_VideoLayerAttr_t stLayerAttr;
};

typedef struct MI_DISP_SetVideoLayerAttr_s MI_DISP_SetVideoLayerAttr_t;

struct MI_DISP_GetVideoLayerAttr_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_VideoLayerAttr_t stLayerAttr;
};

typedef struct MI_DISP_GetVideoLayerAttr_s MI_DISP_GetVideoLayerAttr_t;

struct MI_DISP_BindVideoLayer_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_DEV DispDev;
};

typedef struct MI_DISP_BindVideoLayer_s MI_DISP_BindVideoLayer_t;

struct MI_DISP_UnBindVideoLayer_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_DEV DispDev;
};

typedef struct MI_DISP_UnBindVideoLayer_s MI_DISP_UnBindVideoLayer_t;

struct MI_DISP_SetPlayToleration_s
{
    MI_DISP_LAYER DispLayer;
    MI_U32 u32Toleration;
};

typedef struct MI_DISP_SetPlayToleration_s MI_DISP_SetPlayToleration_t;

struct MI_DISP_GetPlayToleration_s
{
    MI_DISP_LAYER DispLayer;
    MI_U32 u32Toleration;
};

typedef struct MI_DISP_GetPlayToleration_s MI_DISP_GetPlayToleration_t;

struct MI_DISP_GetOutputTiming_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_OutputTiming_e eOutputTiming;
    MI_DISP_SyncInfo_t stSyncInfo;
};

typedef struct MI_DISP_GetOutputTiming_s MI_DISP_GetOutputTiming_t;

struct MI_DISP_GetScreenFrame_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_VideoFrame_t stVFrame;
};

typedef struct MI_DISP_GetScreenFrame_s MI_DISP_GetScreenFrame_t;

struct MI_DISP_ReleaseScreenFrame_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_VideoFrame_t stVFrame;
};

typedef struct MI_DISP_ReleaseScreenFrame_s MI_DISP_ReleaseScreenFrame_t;

struct MI_DISP_SetInputPortAttr_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
    MI_DISP_InputPortAttr_t stInputPortAttr;
};

typedef struct MI_DISP_SetInputPortAttr_s MI_DISP_SetInputPortAttr_t;

struct MI_DISP_GetInputPortAttr_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
    MI_DISP_InputPortAttr_t stInputPortAttr;
};

typedef struct MI_DISP_GetInputPortAttr_s MI_DISP_GetInputPortAttr_t;

struct MI_DISP_EnableInputPort_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
};

typedef struct MI_DISP_EnableInputPort_s MI_DISP_EnableInputPort_t;

struct MI_DISP_DisableInputPort_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
};

typedef struct MI_DISP_DisableInputPort_s MI_DISP_DisableInputPort_t;

struct MI_DISP_SetInputPortDispPos_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
    MI_DISP_Position_t stDispPos;
};

typedef struct MI_DISP_SetInputPortDispPos_s MI_DISP_SetInputPortDispPos_t;

struct MI_DISP_GetInputPortDispPos_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
    MI_DISP_Position_t stDispPos;
};

typedef struct MI_DISP_GetInputPortDispPos_s MI_DISP_GetInputPortDispPos_t;

struct MI_DISP_PauseInputPort_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
};

typedef struct MI_DISP_PauseInputPort_s MI_DISP_PauseInputPort_t;

struct MI_DISP_ResumeInputPort_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
};

typedef struct MI_DISP_ResumeInputPort_s MI_DISP_ResumeInputPort_t;

struct MI_DISP_StepInputPort_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
};

typedef struct MI_DISP_StepInputPort_s MI_DISP_StepInputPort_t;

struct MI_DISP_ShowInputPort_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
};

typedef struct MI_DISP_ShowInputPort_s MI_DISP_ShowInputPort_t;

struct MI_DISP_HideInputPort_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
};

typedef struct MI_DISP_HideInputPort_s MI_DISP_HideInputPort_t;

struct MI_DISP_SetInputPortSyncMode_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
    MI_DISP_SyncMode_e eMode;
};

typedef struct MI_DISP_SetInputPortSyncMode_s MI_DISP_SetInputPortSyncMode_t;

struct MI_DISP_QueryInputPortStat_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
    MI_DISP_QueryChannelStatus_t stStatus;
};

typedef struct MI_DISP_QueryInputPortStat_s MI_DISP_QueryInputPortStat_t;

struct MI_DISP_SetZoomInWindow_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
    MI_DISP_VidWinRect_t stCropWin;
};

typedef struct MI_DISP_SetZoomInWindow_s MI_DISP_SetZoomInWindow_t;

struct MI_DISP_GetVgaParam_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_VgaParam_t stVgaParam;
};

typedef struct MI_DISP_GetVgaParam_s MI_DISP_GetVgaParam_t;

struct MI_DISP_SetVgaParam_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_VgaParam_t stVgaParam;
};

typedef struct MI_DISP_SetVgaParam_s MI_DISP_SetVgaParam_t;

struct MI_DISP_GetHdmiParam_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_HdmiParam_t stHdmiParam;
};

typedef struct MI_DISP_GetHdmiParam_s MI_DISP_GetHdmiParam_t;

struct MI_DISP_SetHdmiParam_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_HdmiParam_t stHdmiParam;
};

typedef struct MI_DISP_SetHdmiParam_s MI_DISP_SetHdmiParam_t;

struct MI_DISP_GetLcdParam_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_LcdParam_t stLcdParam;
};

typedef struct MI_DISP_GetLcdParam_s MI_DISP_GetLcdParam_t;

struct MI_DISP_SetLcdParam_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_LcdParam_t stLcdParam;
};

typedef struct MI_DISP_SetLcdParam_s MI_DISP_SetLcdParam_t;

struct MI_DISP_GetCvbsParam_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_CvbsParam_t stCvbsParam;
};

typedef struct MI_DISP_GetCvbsParam_s MI_DISP_GetCvbsParam_t;

struct MI_DISP_SetCvbsParam_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_CvbsParam_t stCvbsParam;
};

typedef struct MI_DISP_SetCvbsParam_s MI_DISP_SetCvbsParam_t;

struct MI_DISP_ClearInportBuffParam_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
    MI_BOOL bClrAll;
};

typedef struct MI_DISP_ClearInportBuffParam_s MI_DISP_ClearInportBuff_t;

struct MI_DISP_SetRotateConfig_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_RotateConfig_t stRotateConfig;
};

typedef struct MI_DISP_SetRotateConfig_s MI_DISP_SetRotateConfig_t;

struct MI_DISP_SetColorTempInfo_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_ColorTemperature_t stColorTempInfo;
};

typedef struct MI_DISP_SetColorTempInfo_s MI_DISP_SetColorTempInfo_t;

struct MI_DISP_GetColorTempInfo_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_ColorTemperature_t stColorTempInfo;
};

typedef struct MI_DISP_GetColorTempInfo_s MI_DISP_GetColorTempInfo_t;

struct MI_DISP_SetGammaParam_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_GammaParam_t stGammaParam;
};

typedef struct MI_DISP_SetGammaParam_s MI_DISP_SetGammaParam_t;

#define MI_DISP_IOCTL_MAGIC 'i'
#define MI_DISP_ENABLE _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_ENABLE, MI_DISP_DEV)
#define MI_DISP_DISABLE _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_DISABLE, MI_DISP_DEV)
#define MI_DISP_SET_PUB_ATTR _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_SET_PUB_ATTR, MI_DISP_SetPubAttr_t)
#define MI_DISP_GET_PUB_ATTR _IOWR(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_GET_PUB_ATTR, MI_DISP_GetPubAttr_t)
#define MI_DISP_DEVICE_ATTACH _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_DEVICE_ATTACH, MI_DISP_DeviceAttach_t)
#define MI_DISP_DEVICE_DETACH _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_DEVICE_DETACH, MI_DISP_DeviceDetach_t)
#define MI_DISP_ENABLE_VIDEO_LAYER _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_ENABLE_VIDEO_LAYER, MI_DISP_LAYER)
#define MI_DISP_DISABLE_VIDEO_LAYER _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_DISABLE_VIDEO_LAYER, MI_DISP_LAYER)
#define MI_DISP_SET_VIDEO_LAYER_ATTR _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_SET_VIDEO_LAYER_ATTR, MI_DISP_SetVideoLayerAttr_t)
#define MI_DISP_GET_VIDEO_LAYER_ATTR _IOWR(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_GET_VIDEO_LAYER_ATTR, MI_DISP_GetVideoLayerAttr_t)
#define MI_DISP_BIND_VIDEO_LAYER _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_BIND_VIDEO_LAYER, MI_DISP_BindVideoLayer_t)
#define MI_DISP_UN_BIND_VIDEO_LAYER _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_UN_BIND_VIDEO_LAYER, MI_DISP_UnBindVideoLayer_t)
#define MI_DISP_SET_PLAY_TOLERATION _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_SET_PLAY_TOLERATION, MI_DISP_SetPlayToleration_t)
#define MI_DISP_GET_PLAY_TOLERATION _IOWR(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_GET_PLAY_TOLERATION, MI_DISP_GetPlayToleration_t)
#define MI_DISP_GET_OUTPUTTIMING _IOWR(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_GET_OUTPUTTIMING, MI_DISP_GetOutputTiming_t)
#define MI_DISP_SET_VIDEO_LAYER_ATTR_BEGIN _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_SET_VIDEO_LAYER_ATTR_BEGIN, MI_DISP_LAYER)
#define MI_DISP_SET_VIDEO_LAYER_ATTR_END _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_SET_VIDEO_LAYER_ATTR_END, MI_DISP_LAYER)
#define MI_DISP_SET_INPUT_PORT_ATTR _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_SET_INPUT_PORT_ATTR, MI_DISP_SetInputPortAttr_t)
#define MI_DISP_GET_INPUT_PORT_ATTR _IOWR(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_GET_INPUT_PORT_ATTR, MI_DISP_GetInputPortAttr_t)
#define MI_DISP_ENABLE_INPUT_PORT _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_ENABLE_INPUT_PORT, MI_DISP_EnableInputPort_t)
#define MI_DISP_DISABLE_INPUT_PORT _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_DISABLE_INPUT_PORT, MI_DISP_DisableInputPort_t)
#define MI_DISP_SET_INPUT_PORT_DISP_POS _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_SET_INPUT_PORT_DISP_POS, MI_DISP_SetInputPortDispPos_t)
#define MI_DISP_GET_INPUT_PORT_DISP_POS _IOWR(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_GET_INPUT_PORT_DISP_POS, MI_DISP_GetInputPortDispPos_t)
#define MI_DISP_PAUSE_INPUT_PORT _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_PAUSE_INPUT_PORT, MI_DISP_PauseInputPort_t)
#define MI_DISP_RESUME_INPUT_PORT _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_RESUME_INPUT_PORT, MI_DISP_ResumeInputPort_t)
#define MI_DISP_STEP_INPUT_PORT _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_STEP_INPUT_PORT, MI_DISP_StepInputPort_t)
#define MI_DISP_SHOW_INPUT_PORT _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_SHOW_INPUT_PORT, MI_DISP_ShowInputPort_t)
#define MI_DISP_HIDE_INPUT_PORT _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_HIDE_INPUT_PORT, MI_DISP_HideInputPort_t)
#define MI_DISP_SET_INPUT_PORT_SYNC_MODE _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_SET_INPUT_PORT_SYNC_MODE, MI_DISP_SetInputPortSyncMode_t)
#define MI_DISP_QUERY_INPUT_PORT_STAT _IOWR(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_QUERY_INPUT_PORT_STAT, MI_DISP_QueryInputPortStat_t)
#define MI_DISP_SET_ZOOM_WINDOW _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_SET_ZOOM_WINDOW, MI_DISP_SetZoomInWindow_t)
#define MI_DISP_GET_VGA_PARAM _IOWR(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_GET_VGA_PARAM, MI_DISP_GetVgaParam_t)
#define MI_DISP_SET_VGA_PARAM _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_SET_VGA_PARAM, MI_DISP_SetVgaParam_t)
#define MI_DISP_GET_HDMI_PARAM _IOWR(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_GET_HDMI_PARAM, MI_DISP_GetHdmiParam_t)
#define MI_DISP_SET_HDMI_PARAM _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_SET_HDMI_PARAM, MI_DISP_SetHdmiParam_t)
#define MI_DISP_GET_LCD_PARAM _IOWR(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_GET_LCD_PARAM, MI_DISP_GetLcdParam_t)
#define MI_DISP_SET_LCD_PARAM _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_SET_LCD_PARAM, MI_DISP_SetLcdParam_t)
#define MI_DISP_GET_CVBS_PARAM _IOWR(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_GET_CVBS_PARAM, MI_DISP_GetCvbsParam_t)
#define MI_DISP_SET_CVBS_PARAM _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_SET_CVBS_PARAM, MI_DISP_SetCvbsParam_t)
#define MI_DISP_CLEAR_INPORT_BUFFER _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_CLEAR_INPORT_BUFFER, MI_DISP_ClearInportBuff_t)
#define MI_DISP_SET_VIDEO_LAYER_ROTATE_MODE _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_SET_VIDEO_LAYER_ROTATE_MODE, MI_DISP_SetRotateConfig_t)
#define MI_DISP_SET_COLOR_TEMPERATURE _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_SET_COLOR_TEMPERATURE, MI_DISP_SetColorTempInfo_t)
#define MI_DISP_GET_COLOR_TEMPERATURE _IOWR(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_GET_COLOR_TEMPERATURE, MI_DISP_GetColorTempInfo_t)
#define MI_DISP_SET_GAMMA_PARAM _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_SET_GAMMA_PARAM, MI_DISP_SetGammaParam_t)
#define MI_DISP_SET_WBC_SOURCE _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_SET_WBC_SOURCE, MI_DISP_SetWbcSource_t)
#define MI_DISP_GET_WBC_SOURCE _IOWR(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_GET_WBC_SOURCE, MI_DISP_GetWbcSource_t)
#define MI_DISP_SET_WBC_ATTR _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_SET_WBC_ATTR, MI_DISP_SetWbcAttr_t)
#define MI_DISP_GET_WBC_ATTR _IOWR(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_GET_WBC_ATTR, MI_DISP_GetWbcAttr_t)
#define MI_DISP_WBC_ENABLE _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_WBC_ENABLE, MI_DISP_WBC)
#define MI_DISP_WBC_DISABLE _IOW(MI_DISP_IOCTL_MAGIC, E_MI_DISP_CMD_WBC_DISABLE, MI_DISP_WBC)

#endif
