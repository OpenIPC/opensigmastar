#ifndef _DISP_IOCTL_H_
#define _DISP_IOCTL_H_

#include <sys/ioctl.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_disp_datatype.h"

typedef struct MI_DISP_SetPubAttr_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_PubAttr_t stPubAttr;
} MI_DISP_SetPubAttr_t;

typedef struct MI_DISP_GetPubAttr_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_PubAttr_t stPubAttr;
} MI_DISP_GetPubAttr_t;

typedef struct MI_DISP_DeviceAttach_s
{
    MI_DISP_DEV DispSrcDev;
    MI_DISP_DEV DispDstDev;
} MI_DISP_DeviceAttach_t;

typedef struct MI_DISP_DeviceDetach_s
{
    MI_DISP_DEV DispSrcDev;
    MI_DISP_DEV DispDstDev;
} MI_DISP_DeviceDetach_t;

typedef struct MI_DISP_SetVideoLayerAttr_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_VideoLayerAttr_t stLayerAttr;
} MI_DISP_SetVideoLayerAttr_t;

typedef struct MI_DISP_GetVideoLayerAttr_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_VideoLayerAttr_t stLayerAttr;
} MI_DISP_GetVideoLayerAttr_t;

typedef struct MI_DISP_BindVideoLayer_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_DEV DispDev;
} MI_DISP_BindVideoLayer_t;

typedef struct MI_DISP_UnBindVideoLayer_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_DEV DispDev;
} MI_DISP_UnBindVideoLayer_t;

typedef struct MI_DISP_SetPlayToleration_s
{
    MI_DISP_LAYER DispLayer;
    MI_U32 u32Toleration;
} MI_DISP_SetPlayToleration_t;

typedef struct MI_DISP_GetPlayToleration_s
{
    MI_DISP_LAYER DispLayer;
    MI_U32 u32Toleration;
} MI_DISP_GetPlayToleration_t;

typedef struct MI_DISP_GetOutputTiming_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_OutputTiming_e eOutputTiming;
    MI_DISP_SyncInfo_t stSyncInfo;
} MI_DISP_GetOutputTiming_t;

typedef struct MI_DISP_GetScreenFrame_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_VideoFrame_t stVFrame;
} MI_DISP_GetScreenFrame_t;

typedef struct MI_DISP_ReleaseScreenFrame_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_VideoFrame_t stVFrame;
} MI_DISP_ReleaseScreenFrame_t;

typedef struct MI_DISP_SetInputPortAttr_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
    MI_DISP_InputPortAttr_t stInputPortAttr;
} MI_DISP_SetInputPortAttr_t;

typedef struct MI_DISP_GetInputPortAttr_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
    MI_DISP_InputPortAttr_t stInputPortAttr;
} MI_DISP_GetInputPortAttr_t;

typedef struct MI_DISP_EnableInputPort_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
} MI_DISP_EnableInputPort_t;

typedef struct MI_DISP_DisableInputPort_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
} MI_DISP_DisableInputPort_t;

typedef struct MI_DISP_SetInputPortDispPos_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
    MI_DISP_Position_t stDispPos;
} MI_DISP_SetInputPortDispPos_t;

typedef struct MI_DISP_GetInputPortDispPos_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
    MI_DISP_Position_t stDispPos;
} MI_DISP_GetInputPortDispPos_t;

typedef struct MI_DISP_PauseInputPort_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
} MI_DISP_PauseInputPort_t;

typedef struct MI_DISP_ResumeInputPort_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
} MI_DISP_ResumeInputPort_t;

typedef struct MI_DISP_StepInputPort_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
} MI_DISP_StepInputPort_t;

typedef struct MI_DISP_ShowInputPort_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
} MI_DISP_ShowInputPort_t;

typedef struct MI_DISP_HideInputPort_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
} MI_DISP_HideInputPort_t;

typedef struct MI_DISP_SetInputPortSyncMode_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
    MI_DISP_SyncMode_e eMode;
} MI_DISP_SetInputPortSyncMode_t;

typedef struct MI_DISP_QueryInputPortStat_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
    MI_DISP_QueryChannelStatus_t stStatus;
} MI_DISP_QueryInputPortStat_t;

typedef struct MI_DISP_SetZoomInWindow_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
    MI_DISP_VidWinRect_t stCropWin;
} MI_DISP_SetZoomInWindow_t;

typedef struct MI_DISP_GetVgaParam_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_VgaParam_t stVgaParam;
} MI_DISP_GetVgaParam_t;

typedef struct MI_DISP_SetVgaParam_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_VgaParam_t stVgaParam;
} MI_DISP_SetVgaParam_t;

typedef struct MI_DISP_GetHdmiParam_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_HdmiParam_t stHdmiParam;
} MI_DISP_GetHdmiParam_t;

typedef struct MI_DISP_SetHdmiParam_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_HdmiParam_t stHdmiParam;
} MI_DISP_SetHdmiParam_t;

typedef struct MI_DISP_GetLcdParam_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_LcdParam_t stLcdParam;
} MI_DISP_GetLcdParam_t;

typedef struct MI_DISP_SetLcdParam_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_LcdParam_t stLcdParam;
} MI_DISP_SetLcdParam_t;

typedef struct MI_DISP_GetCvbsParam_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_CvbsParam_t stCvbsParam;
} MI_DISP_GetCvbsParam_t;

typedef struct MI_DISP_SetCvbsParam_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_CvbsParam_t stCvbsParam;
} MI_DISP_SetCvbsParam_t;

typedef struct MI_DISP_ClearInportBuffParam_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
    MI_BOOL bClrAll;
} MI_DISP_ClearInportBuff_t;

typedef struct MI_DISP_GetInputPortPts_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
    MI_U64 u64Pts;
} MI_DISP_GetInputPortPts_t;

typedef struct MI_DISP_SetPqConfig_s
{
    MI_DISP_DEV DispDev;
    MI_U32 u32PqId;
} MI_DISP_SetPqConfig_t;

typedef struct MI_DISP_SetRotateConfig_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_RotateConfig_t stRotateConfig;
} MI_DISP_SetRotateConfig_t;

typedef struct MI_DISP_SetColorTempInfo_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_ColorTemperature_t stColorTempInfo;
} MI_DISP_SetColorTempInfo_t;

typedef struct MI_DISP_GetColorTempInfo_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_ColorTemperature_t stColorTempInfo;
} MI_DISP_GetColorTempInfo_t;

typedef struct MI_DISP_SetGammaParam_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_GammaParam_t stGammaParam;
} MI_DISP_SetGammaParam_t;

#define MI_DISP_ENABLE                       _IOW('i', 0, MI_DISP_DEV)
#define MI_DISP_DISABLE                      _IOW('i', 1, MI_DISP_DEV)
#define MI_DISP_SET_PUB_ATTR                 _IOW('i', 2, MI_DISP_SetPubAttr_t)
#define MI_DISP_GET_PUB_ATTR                 _IOWR('i', 3, MI_DISP_GetPubAttr_t)
#define MI_DISP_DEVICE_ATTACH                _IOW('i', 4, MI_DISP_DeviceAttach_t)
#define MI_DISP_DEVICE_DETACH                _IOW('i', 5, MI_DISP_DeviceDetach_t)
#define MI_DISP_ENABLE_VIDEO_LAYER           _IOW('i', 6, MI_DISP_LAYER)
#define MI_DISP_DISABLE_VIDEO_LAYER          _IOW('i', 7, MI_DISP_LAYER)
#define MI_DISP_SET_VIDEO_LAYER_ATTR         _IOW('i', 8, MI_DISP_SetVideoLayerAttr_t)
#define MI_DISP_GET_VIDEO_LAYER_ATTR         _IOWR('i', 9, MI_DISP_GetVideoLayerAttr_t)
#define MI_DISP_BIND_VIDEO_LAYER             _IOW('i', 10, MI_DISP_BindVideoLayer_t)
#define MI_DISP_UN_BIND_VIDEO_LAYER          _IOW('i', 11, MI_DISP_UnBindVideoLayer_t)
#define MI_DISP_SET_PLAY_TOLERATION          _IOW('i', 13, MI_DISP_SetPlayToleration_t)
#define MI_DISP_GET_PLAY_TOLERATION          _IOWR('i', 14, MI_DISP_GetPlayToleration_t)
#define MI_DISP_GET_SCREEN_FRAME_SIZE        _IOWR('i', 15, MI_DISP_GetOutputTiming_t)
#define MI_DISP_GET_SCREEN_FRAME     _IOWR('i', 16, MI_DISP_GetScreenFrame_t)
#define MI_DISP_RELEASE_SCREEN_FRAME _IOW('i', 17, MI_DISP_ReleaseScreenFrame_t)
#define MI_DISP_SET_VIDEO_LAYER_ATTR_BEGIN   _IOW('i', 18, MI_DISP_LAYER)
#define MI_DISP_SET_VIDEO_LAYER_ATTR_END     _IOW('i', 19, MI_DISP_LAYER)
#define MI_DISP_SET_INPUT_PORT_ATTR          _IOW('i', 20, MI_DISP_SetInputPortAttr_t)
#define MI_DISP_GET_INPUT_PORT_ATTR          _IOWR('i', 21, MI_DISP_GetInputPortAttr_t)
#define MI_DISP_ENABLE_INPUT_PORT            _IOW('i', 22, MI_DISP_EnableInputPort_t)
#define MI_DISP_DISABLE_INPUT_PORT           _IOW('i', 23, MI_DISP_DisableInputPort_t)
#define MI_DISP_SET_INPUT_PORT_DISP_POS      _IOW('i', 24, MI_DISP_SetInputPortDispPos_t)
#define MI_DISP_GET_INPUT_PORT_DISP_POS      _IOWR('i', 25, MI_DISP_GetInputPortDispPos_t)
#define MI_DISP_PAUSE_INPUT_PORT             _IOW('i', 26, MI_DISP_PauseInputPort_t)
#define MI_DISP_RESUME_INPUT_PORT            _IOW('i', 27, MI_DISP_ResumeInputPort_t)
#define MI_DISP_STEP_INPUT_PORT              _IOW('i', 28, MI_DISP_StepInputPort_t)
#define MI_DISP_SHOW_INPUT_PORT              _IOW('i', 29, MI_DISP_ShowInputPort_t)
#define MI_DISP_HIDE_INPUT_PORT              _IOW('i', 30, MI_DISP_HideInputPort_t)
#define MI_DISP_SET_INPUT_PORT_SYNC_MODE     _IOW('i', 31, MI_DISP_SetInputPortSyncMode_t)
#define MI_DISP_QUERY_INPUT_PORT_STAT        _IOW('i', 32, MI_DISP_QueryInputPortStat_t)
#define MI_DISP_SET_ZOOM_IN_WINDOW           _IOW('i', 33, MI_DISP_SetZoomInWindow_t)
#define MI_DISP_GET_VGA_PARAM                _IOWR('i', 34, MI_DISP_GetVgaParam_t)
#define MI_DISP_SET_VGA_PARAM                _IOW('i', 35, MI_DISP_SetVgaParam_t)
#define MI_DISP_GET_HDMI_PARAM               _IOWR('i', 36, MI_DISP_GetHdmiParam_t)
#define MI_DISP_SET_HDMI_PARAM               _IOW('i', 37, MI_DISP_SetHdmiParam_t)
#define MI_DISP_GET_LCD_PARAM                _IOWR('i', 38, MI_DISP_GetLcdParam_t)
#define MI_DISP_SET_LCD_PARAM                _IOW('i', 39, MI_DISP_SetLcdParam_t)
#define MI_DISP_GET_CVBS_PARAM               _IOWR('i', 40, MI_DISP_GetCvbsParam_t)
#define MI_DISP_SET_CVBS_PARAM               _IOW('i', 41, MI_DISP_SetCvbsParam_t)
#define MI_DISP_CLEAR_INPUT_PORT_BUFFER      _IOW('i', 42, MI_DISP_ClearInportBuff_t)
#define MI_DISP_SET_VIDEO_LAYER_ROTATE_MODE  _IOW('i', 43, MI_DISP_SetRotateConfig_t)
#define MI_DISP_DEVICE_SET_COLOR_TEMPETURE   _IOW('i', 44, MI_DISP_SetColorTempInfo_t)
#define MI_DISP_DEVICE_GET_COLOR_TEMPETURE   _IOWR('i', 45, MI_DISP_GetColorTempInfo_t)
#define MI_DISP_DEVICE_SET_GAMMA_PARAM       _IOW('i', 46, MI_DISP_SetGammaParam_t)
#define MI_DISP_GET_INPUT_PORT_PTS           _IOWR('i', 47, MI_DISP_GetInputPortPts_t)
#define MI_DISP_DEVICE_SET_PQ_CONFIG         _IOW('i', 48, MI_DISP_SetPqConfig_t)

#endif
