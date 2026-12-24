#ifndef _DISP_IOCTL_H_
#define _DISP_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_disp_datatype.h"

typedef struct MI_DISP_SetWbcSource_s
{
    MI_DISP_WBC DispWbc;
    MI_DISP_WBC_Source_t stWbcSource;
} MI_DISP_SetWbcSource_t;

typedef struct MI_DISP_GetWbcSource_s
{
    MI_DISP_WBC DispWbc;
    MI_DISP_WBC_Source_t stWbcSource;
} MI_DISP_GetWbcSource_t;

typedef struct MI_DISP_SetWbcAttr_s
{
    MI_DISP_WBC DispWbc;
    MI_DISP_WBC_Attr_t stWbcAttr;
} MI_DISP_SetWbcAttr_t;

typedef struct MI_DISP_GetWbcAttr_s
{
    MI_DISP_WBC DispWbc;
    MI_DISP_WBC_Attr_t stWbcAttr;
} MI_DISP_GetWbcAttr_t;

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
    MI_DISP_DevAttachAttr_t stDevAttachAttr;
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

#endif
