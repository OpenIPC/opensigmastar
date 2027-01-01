#ifndef _MI_DISP_IMPL_H_
#define _MI_DISP_IMPL_H_

#include "mi_common_datatype.h"
#include "mi_disp_datatype.h"

MI_S32 MI_DISP_IMPL_Enable(MI_DISP_DEV DispDev);

MI_S32 MI_DISP_IMPL_Disable(MI_DISP_DEV DispDev);

MI_S32 MI_DISP_IMPL_SetPubAttr(MI_DISP_DEV DispDev, const MI_DISP_PubAttr_t *pstPubAttr);

MI_S32 MI_DISP_IMPL_GetPubAttr(MI_DISP_DEV DispDev, MI_DISP_PubAttr_t *pstPubAttr);

MI_S32 MI_DISP_IMPL_DeviceAttach(MI_DISP_DEV DispSrcDev, MI_DISP_DEV DispDstDev);

MI_S32 MI_DISP_IMPL_DeviceDetach(MI_DISP_DEV DispSrcDev, MI_DISP_DEV DispDstDev);

MI_S32 MI_DISP_IMPL_EnableVideoLayer(MI_DISP_LAYER DispLayer);

MI_S32 MI_DISP_IMPL_DisableVideoLayer(MI_DISP_LAYER DispLayer);

MI_S32 MI_DISP_IMPL_SetVideoLayerAttr(MI_DISP_LAYER DispLayer, const MI_DISP_VideoLayerAttr_t *pstLayerAttr);

MI_S32 MI_DISP_IMPL_GetVideoLayerAttr(MI_DISP_LAYER DispLayer, MI_DISP_VideoLayerAttr_t *pstLayerAttr);

MI_S32 MI_DISP_IMPL_BindVideoLayer(MI_DISP_LAYER DispLayer, MI_DISP_DEV DispDev);

MI_S32 MI_DISP_IMPL_UnBindVideoLayer(MI_DISP_LAYER DispLayer, MI_DISP_DEV DispDev);

MI_S32 MI_DISP_IMPL_SetPlayToleration(MI_DISP_LAYER DispLayer, MI_U32 u32Toleration);

MI_S32 MI_DISP_IMPL_GetPlayToleration(MI_DISP_LAYER DispLayer, MI_U32 *pu32Toleration);

MI_S32 MI_DISP_IMPL_GetScreenFrame(MI_DISP_LAYER DispLayer, MI_DISP_VideoFrame_t *pstVFrame);

MI_S32 MI_DISP_IMPL_ReleaseScreenFrame(MI_DISP_LAYER DispLayer, MI_DISP_VideoFrame_t *pstVFrame);

MI_S32 MI_DISP_IMPL_SetVideoLayerAttrBegin(MI_DISP_LAYER DispLayer);

MI_S32 MI_DISP_IMPL_SetVideoLayerAttrEnd(MI_DISP_LAYER DispLayer);

MI_S32 MI_DISP_IMPL_SetInputPortAttr(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, const MI_DISP_InputPortAttr_t *pstInputPortAttr);

MI_S32 MI_DISP_IMPL_GetInputPortAttr(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_InputPortAttr_t *pstInputPortAttr);

MI_S32 MI_DISP_IMPL_EnableInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort);

MI_S32 MI_DISP_IMPL_DisableInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort);

MI_S32 MI_DISP_IMPL_SetInputPortDispPos(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, const MI_DISP_Position_t *pstDispPos);

MI_S32 MI_DISP_IMPL_GetInputPortDispPos(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_Position_t *pstDispPos);

MI_S32 MI_DISP_IMPL_PauseInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort);

MI_S32 MI_DISP_IMPL_ResumeInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort);

MI_S32 MI_DISP_IMPL_StepInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort);

MI_S32 MI_DISP_IMPL_ShowInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort);

MI_S32 MI_DISP_IMPL_HideInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort);

MI_S32 MI_DISP_IMPL_SetInputPortSyncMode(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_SyncMode_e eMode);

MI_S32 MI_DISP_IMPL_QueryInputPortStat(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_QueryChannelStatus_t *pstStatus);

MI_S32 MI_DISP_IMPL_SetZoomInWindow(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_VidWinRect_t *pstCropWin);

MI_S32 MI_DISP_IMPL_GetVgaParam(MI_DISP_DEV DispDev, MI_DISP_VgaParam_t *pstVgaParam);

MI_S32 MI_DISP_IMPL_SetVgaParam(MI_DISP_DEV DispDev, MI_DISP_VgaParam_t *pstVgaParam);

MI_S32 MI_DISP_IMPL_GetHdmiParam(MI_DISP_DEV DispDev, MI_DISP_HdmiParam_t *pstHdmiParam);

MI_S32 MI_DISP_IMPL_SetHdmiParam(MI_DISP_DEV DispDev, MI_DISP_HdmiParam_t *pstHdmiParam);

MI_S32 MI_DISP_IMPL_GetLcdParam(MI_DISP_DEV DispDev, MI_DISP_LcdParam_t *pstLcdParam);

MI_S32 MI_DISP_IMPL_SetLcdParam(MI_DISP_DEV DispDev, MI_DISP_LcdParam_t *pstLcdParam);

MI_S32 MI_DISP_IMPL_GetCvbsParam(MI_DISP_DEV DispDev, MI_DISP_CvbsParam_t *pstCvbsParam);

MI_S32 MI_DISP_IMPL_SetCvbsParam(MI_DISP_DEV DispDev, MI_DISP_CvbsParam_t *pstCvbsParam);

MI_S32 MI_DISP_IMPL_DeviceSetColorTempeture(MI_DISP_DEV DispDev, MI_DISP_ColorTemperature_t *pstColorTempInfo);

MI_S32 MI_DISP_IMPL_DeviceGetColorTempeture(MI_DISP_DEV DispDev, MI_DISP_ColorTemperature_t *pstColorTempInfo);

MI_S32 MI_DISP_IMPL_DeviceSetGammaParam(MI_DISP_DEV DispDev, MI_DISP_GammaParam_t *pstGammaParam);

MI_S32 MI_DISP_IMPL_DeInit(void);

MI_S32 MI_DISP_IMPL_Init(void);

MI_S32 MI_DISP_IMPL_GetOutputTiming(MI_DISP_LAYER DispLayer, MI_DISP_OutputTiming_e *pOutputTiming, MI_DISP_SyncInfo_t *pstSyncInfo);

MI_S32 MI_DISP_IMPL_ClearInputPortBuffer(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_BOOL bClrAll, MI_BOOL bWait);

MI_S32 MI_DISP_IMPL_GetInputPortPts(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_U64 *pu64Pts);

MI_S32 MI_DISP_IMPL_DeviceSetPqConfig(MI_DISP_DEV DispDev, MI_U32 u32PqId);

MI_S32 MI_DISP_IMPL_SetVideoLayerRotateMode(MI_DISP_LAYER DispLayer, MI_DISP_RotateConfig_t *pstRotateConfig);

#endif
