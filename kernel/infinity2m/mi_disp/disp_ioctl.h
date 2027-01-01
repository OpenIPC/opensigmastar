#ifndef _DISP_IOCTL_H_
#define _DISP_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_disp_datatype.h"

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

#define MI_DISP_CLEAR_INPUT_PORT_BUFFER _IOW('i', 42, MI_DISP_ClearInportBuff_t)

struct MI_DISP_GetInputPortPts_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
    MI_U64 u64Pts;
};

typedef struct MI_DISP_GetInputPortPts_s MI_DISP_GetInputPortPts_t;

struct MI_DISP_SetPqConfig_s
{
    MI_DISP_DEV DispDev;
    MI_U32 u32PqId;
};

typedef struct MI_DISP_SetPqConfig_s MI_DISP_SetPqConfig_t;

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

#endif
