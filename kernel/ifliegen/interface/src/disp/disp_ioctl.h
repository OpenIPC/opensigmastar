#ifndef _DISP_IOCTL_H_
#define _DISP_IOCTL_H_

typedef struct MI_DISP_BindVideoLayer_s MI_DISP_BindVideoLayer_t;
typedef struct MI_DISP_ClearInportBuffParam_s MI_DISP_ClearInportBuff_t;
typedef struct MI_DISP_CvbsParam_s MI_DISP_CvbsParam_t;
typedef struct MI_DISP_DisableInputPort_s MI_DISP_DisableInputPort_t;
typedef struct MI_DISP_EnableInputPort_s MI_DISP_EnableInputPort_t;
typedef struct MI_DISP_GammaParam_s MI_DISP_GammaParam_t;
typedef struct MI_DISP_GetColorTempInfo_s MI_DISP_GetColorTempInfo_t;
typedef struct MI_DISP_GetCvbsParam_s MI_DISP_GetCvbsParam_t;
typedef struct MI_DISP_GetHdmiParam_s MI_DISP_GetHdmiParam_t;
typedef struct MI_DISP_GetInputPortAttr_s MI_DISP_GetInputPortAttr_t;
typedef struct MI_DISP_GetInputPortDispPos_s MI_DISP_GetInputPortDispPos_t;
typedef struct MI_DISP_GetLcdParam_s MI_DISP_GetLcdParam_t;
typedef struct MI_DISP_GetOutputTiming_s MI_DISP_GetOutputTiming_t;
typedef struct MI_DISP_GetPlayToleration_s MI_DISP_GetPlayToleration_t;
typedef struct MI_DISP_GetPts_s MI_DISP_GetPts_t;
typedef struct MI_DISP_GetPubAttr_s MI_DISP_GetPubAttr_t;
typedef struct MI_DISP_GetReadMipiDsiCmd_s MI_DISP_GetReadMipiDsiCmd_t;
typedef struct MI_DISP_GetVgaParam_s MI_DISP_GetVgaParam_t;
typedef struct MI_DISP_GetVideoLayerAttr_s MI_DISP_GetVideoLayerAttr_t;
typedef struct MI_DISP_GetWbcAttr_s MI_DISP_GetWbcAttr_t;
typedef struct MI_DISP_GetWbcSource_s MI_DISP_GetWbcSource_t;
typedef struct MI_DISP_HdmiParam_s MI_DISP_HdmiParam_t;
typedef struct MI_DISP_HideInputPort_s MI_DISP_HideInputPort_t;
typedef struct MI_DISP_InputPortAttr_s MI_DISP_InputPortAttr_t;
typedef struct MI_DISP_LcdParam_s MI_DISP_LcdParam_t;
typedef struct MI_DISP_PauseInputPort_s MI_DISP_PauseInputPort_t;
typedef struct MI_DISP_Position_s MI_DISP_Position_t;
typedef struct MI_DISP_PowerConfig_s MI_DISP_PowerConfig_t;
typedef struct MI_DISP_PubAttr_s MI_DISP_PubAttr_t;
typedef struct MI_DISP_QueryChannelStatus_s MI_DISP_QueryChannelStatus_t;
typedef struct MI_DISP_QueryInputPortStat_s MI_DISP_QueryInputPortStat_t;
typedef struct MI_DISP_ReadMipiDsiCmd_s MI_DISP_ReadMipiDsiCmd_t;
typedef struct MI_DISP_ResumeInputPort_s MI_DISP_ResumeInputPort_t;
typedef struct MI_DISP_RotateConfig_s MI_DISP_RotateConfig_t;
typedef struct MI_DISP_SetColorTempInfo_s MI_DISP_SetColorTempInfo_t;
typedef struct MI_DISP_SetCvbsParam_s MI_DISP_SetCvbsParam_t;
typedef struct MI_DISP_SetGammaParam_s MI_DISP_SetGammaParam_t;
typedef struct MI_DISP_SetHdmiParam_s MI_DISP_SetHdmiParam_t;
typedef struct MI_DISP_SetInputPortAttr_s MI_DISP_SetInputPortAttr_t;
typedef struct MI_DISP_SetInputPortDispPos_s MI_DISP_SetInputPortDispPos_t;
typedef struct MI_DISP_SetInputPortSyncMode_s MI_DISP_SetInputPortSyncMode_t;
typedef struct MI_DISP_SetLcdParam_s MI_DISP_SetLcdParam_t;
typedef struct MI_DISP_SetPlayToleration_s MI_DISP_SetPlayToleration_t;
typedef struct MI_DISP_SetPowerConfig_s MI_DISP_SetPowerConfig_t;
typedef struct MI_DISP_SetPubAttr_s MI_DISP_SetPubAttr_t;
typedef struct MI_DISP_SetRotateConfig_s MI_DISP_SetRotateConfig_t;
typedef struct MI_DISP_SetVgaParam_s MI_DISP_SetVgaParam_t;
typedef struct MI_DISP_SetVideoLayerAttr_s MI_DISP_SetVideoLayerAttr_t;
typedef struct MI_DISP_SetWbcAttr_s MI_DISP_SetWbcAttr_t;
typedef struct MI_DISP_SetWbcSource_s MI_DISP_SetWbcSource_t;
typedef struct MI_DISP_SetWriteMipiDsiCmd_s MI_DISP_SetWriteMipiDsiCmd_t;
typedef struct MI_DISP_SetZoomInWindow_s MI_DISP_SetZoomInWindow_t;
typedef struct MI_DISP_ShowInputPort_s MI_DISP_ShowInputPort_t;
typedef struct MI_DISP_StepInputPort_s MI_DISP_StepInputPort_t;
typedef struct MI_DISP_SyncInfo_s MI_DISP_SyncInfo_t;
typedef struct MI_DISP_UnBindVideoLayer_s MI_DISP_UnBindVideoLayer_t;
typedef struct MI_DISP_VgaParam_s MI_DISP_VgaParam_t;
typedef struct MI_DISP_VidWin_Rect_s MI_DISP_VidWinRect_t;
typedef struct MI_DISP_VideoLayerAttr_s MI_DISP_VideoLayerAttr_t;
typedef struct MI_DISP_WBC_Attr_s MI_DISP_WBC_Attr_t;
typedef struct MI_DISP_WBC_Source_s MI_DISP_WBC_Source_t;
typedef struct MI_DISP_WriteMipiDsiCmd_s MI_DISP_WriteMipiDsiCmd_t;

#include "mi_common_datatype.h"
#include "mi_disp_datatype.h"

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

struct MI_DISP_GetPts_s
{
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
    MI_U64 u64pts;
};

typedef struct MI_DISP_GetPts_s MI_DISP_GetPts_t;

struct MI_DISP_SetPowerConfig_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_PowerConfig_t stPowerConfig;
};

typedef struct MI_DISP_SetPowerConfig_s MI_DISP_SetPowerConfig_t;

struct MI_DISP_SetWriteMipiDsiCmd_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_WriteMipiDsiCmd_t stWriteMipiDsiCmd;
};

typedef struct MI_DISP_SetWriteMipiDsiCmd_s MI_DISP_SetWriteMipiDsiCmd_t;

struct MI_DISP_GetReadMipiDsiCmd_s
{
    MI_DISP_DEV DispDev;
    MI_DISP_ReadMipiDsiCmd_t stReadMipiDsiCmd;
};

typedef struct MI_DISP_GetReadMipiDsiCmd_s MI_DISP_GetReadMipiDsiCmd_t;

#endif
