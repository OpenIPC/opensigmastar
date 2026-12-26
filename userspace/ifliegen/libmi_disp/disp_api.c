#define MI_MODULE_NAME "disp"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_disp_datatype.h"
#include "disp_ioctl.h"
#include "mi_syscall.h"

#define MI_DISP_ENABLE                      _IOW('i', 0, MI_DISP_DEV)
#define MI_DISP_DISABLE                     _IOW('i', 1, MI_DISP_DEV)
#define MI_DISP_SET_PUB_ATTR                _IOW('i', 2, MI_DISP_SetPubAttr_t)
#define MI_DISP_GET_PUB_ATTR                _IOWR('i', 3, MI_DISP_GetPubAttr_t)
#define MI_DISP_ENABLE_VIDEO_LAYER          _IOW('i', 4, MI_DISP_LAYER)
#define MI_DISP_DISABLE_VIDEO_LAYER         _IOW('i', 5, MI_DISP_LAYER)
#define MI_DISP_SET_VIDEO_LAYER_ATTR        _IOW('i', 6, MI_DISP_SetVideoLayerAttr_t)
#define MI_DISP_GET_VIDEO_LAYER_ATTR        _IOWR('i', 7, MI_DISP_GetVideoLayerAttr_t)
#define MI_DISP_BIND_VIDEO_LAYER            _IOW('i', 8, MI_DISP_BindVideoLayer_t)
#define MI_DISP_UN_BIND_VIDEO_LAYER         _IOW('i', 9, MI_DISP_UnBindVideoLayer_t)
#define MI_DISP_SET_PLAY_TOLERATION         _IOW('i', 11, MI_DISP_SetPlayToleration_t)
#define MI_DISP_GET_PLAY_TOLERATION         _IOWR('i', 12, MI_DISP_GetPlayToleration_t)
#define MI_DISP_SET_VIDEO_LAYER_ATTR_BEGIN  _IOW('i', 14, MI_DISP_LAYER)
#define MI_DISP_SET_VIDEO_LAYER_ATTR_END    _IOW('i', 15, MI_DISP_LAYER)
#define MI_DISP_SET_INPUT_PORT_ATTR         _IOW('i', 16, MI_DISP_SetInputPortAttr_t)
#define MI_DISP_GET_INPUT_PORT_ATTR         _IOWR('i', 17, MI_DISP_GetInputPortAttr_t)
#define MI_DISP_ENABLE_INPUT_PORT           _IOW('i', 18, MI_DISP_EnableInputPort_t)
#define MI_DISP_DISABLE_INPUT_PORT          _IOW('i', 19, MI_DISP_DisableInputPort_t)
#define MI_DISP_SET_INPUT_PORT_DISP_POS     _IOW('i', 20, MI_DISP_SetInputPortDispPos_t)
#define MI_DISP_GET_INPUT_PORT_DISP_POS     _IOWR('i', 21, MI_DISP_GetInputPortDispPos_t)
#define MI_DISP_PAUSE_INPUT_PORT            _IOW('i', 22, MI_DISP_PauseInputPort_t)
#define MI_DISP_RESUME_INPUT_PORT           _IOW('i', 23, MI_DISP_ResumeInputPort_t)
#define MI_DISP_STEP_INPUT_PORT             _IOW('i', 24, MI_DISP_StepInputPort_t)
#define MI_DISP_SHOW_INPUT_PORT             _IOW('i', 25, MI_DISP_ShowInputPort_t)
#define MI_DISP_HIDE_INPUT_PORT             _IOW('i', 26, MI_DISP_HideInputPort_t)
#define MI_DISP_SET_INPUT_PORT_SYNC_MODE    _IOW('i', 27, MI_DISP_SetInputPortSyncMode_t)
#define MI_DISP_QUERY_INPUT_PORT_STAT       _IOWR('i', 28, MI_DISP_QueryInputPortStat_t)
#define MI_DISP_SET_ZOOM_WINDOW             _IOW('i', 29, MI_DISP_SetZoomInWindow_t)
#define MI_DISP_GET_VGA_PARAM               _IOWR('i', 30, MI_DISP_GetVgaParam_t)
#define MI_DISP_SET_VGA_PARAM               _IOW('i', 31, MI_DISP_SetVgaParam_t)
#define MI_DISP_GET_HDMI_PARAM              _IOWR('i', 32, MI_DISP_GetHdmiParam_t)
#define MI_DISP_SET_HDMI_PARAM              _IOW('i', 33, MI_DISP_SetHdmiParam_t)
#define MI_DISP_GET_LCD_PARAM               _IOWR('i', 34, MI_DISP_GetLcdParam_t)
#define MI_DISP_SET_LCD_PARAM               _IOW('i', 35, MI_DISP_SetLcdParam_t)
#define MI_DISP_GET_CVBS_PARAM              _IOWR('i', 36, MI_DISP_GetCvbsParam_t)
#define MI_DISP_SET_CVBS_PARAM              _IOW('i', 37, MI_DISP_SetCvbsParam_t)
#define MI_DISP_CLEAR_INPORT_BUFFER         _IOW('i', 38, MI_DISP_ClearInportBuff_t)
#define MI_DISP_SET_VIDEO_LAYER_ROTATE_MODE _IOW('i', 39, MI_DISP_SetRotateConfig_t)
#define MI_DISP_SET_COLOR_TEMPERATURE       _IOW('i', 40, MI_DISP_SetColorTempInfo_t)
#define MI_DISP_GET_COLOR_TEMPERATURE       _IOWR('i', 41, MI_DISP_GetColorTempInfo_t)
#define MI_DISP_SET_GAMMA_PARAM             _IOW('i', 42, MI_DISP_SetGammaParam_t)
#define MI_DISP_SET_WBC_SOURCE              _IOW('i', 43, MI_DISP_SetWbcSource_t)
#define MI_DISP_GET_WBC_SOURCE              _IOWR('i', 44, MI_DISP_GetWbcSource_t)
#define MI_DISP_SET_WBC_ATTR                _IOW('i', 45, MI_DISP_SetWbcAttr_t)
#define MI_DISP_GET_WBC_ATTR                _IOWR('i', 46, MI_DISP_GetWbcAttr_t)
#define MI_DISP_WBC_ENABLE                  _IOW('i', 47, MI_DISP_WBC)
#define MI_DISP_WBC_DISABLE                 _IOW('i', 48, MI_DISP_WBC)
#define MI_DISP_GET_CURRENT_PTS             _IOWR('i', 49, MI_DISP_GetPts_t)
#define MI_DISP_SET_POWER_CONFIG            _IOW('i', 50, MI_DISP_SetPowerConfig_t)
#define MI_DISP_WRITE_MIPI_DSI_CMD          _IOW('i', 51, MI_DISP_SetWriteMipiDsiCmd_t)
#define MI_DISP_READ_MIPI_DSI_CMD           _IOWR('i', 52, MI_DISP_GetReadMipiDsiCmd_t)

MI_MODULE_DEFINE()

MI_S32 MI_DISP_Enable(MI_DISP_DEV DispDev)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_SOC_ID(DispDev), MI_DISP_ENABLE, &DispDev);

    return s32Ret;
}

MI_S32 MI_DISP_Disable(MI_DISP_DEV DispDev)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_SOC_ID(DispDev), MI_DISP_DISABLE, &DispDev);

    return s32Ret;
}

MI_S32 MI_DISP_SetPubAttr(MI_DISP_DEV DispDev, const MI_DISP_PubAttr_t *pstPubAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_SetPubAttr_t stSetPubAttr;

    if (pstPubAttr == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stSetPubAttr, 0, sizeof(MI_DISP_SetPubAttr_t));
    stSetPubAttr.DispDev = DispDev;
    memcpy(&stSetPubAttr.stPubAttr, pstPubAttr, sizeof(stSetPubAttr.stPubAttr));
    s32Ret = MI_SYSCALL(MI_SOC_ID(DispDev), MI_DISP_SET_PUB_ATTR, &stSetPubAttr);

    return s32Ret;
}

MI_S32 MI_DISP_GetPubAttr(MI_DISP_DEV DispDev, MI_DISP_PubAttr_t *pstPubAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_GetPubAttr_t stGetPubAttr;

    if (pstPubAttr == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stGetPubAttr, 0, sizeof(MI_DISP_GetPubAttr_t));
    stGetPubAttr.DispDev = DispDev;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DispDev), MI_DISP_GET_PUB_ATTR, &stGetPubAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstPubAttr, &stGetPubAttr.stPubAttr, sizeof(stGetPubAttr.stPubAttr));
    }

    return s32Ret;
}

MI_S32 MI_DISP_EnableVideoLayer(MI_DISP_LAYER DispLayer)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(0, MI_DISP_ENABLE_VIDEO_LAYER, &DispLayer);

    return s32Ret;
}

MI_S32 MI_DISP_DisableVideoLayer(MI_DISP_LAYER DispLayer)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(0, MI_DISP_DISABLE_VIDEO_LAYER, &DispLayer);

    return s32Ret;
}

MI_S32 MI_DISP_SetVideoLayerAttr(MI_DISP_LAYER DispLayer, const MI_DISP_VideoLayerAttr_t *pstLayerAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_SetVideoLayerAttr_t stSetVideoLayerAttr;

    if (pstLayerAttr == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stSetVideoLayerAttr, 0, sizeof(MI_DISP_SetVideoLayerAttr_t));
    stSetVideoLayerAttr.DispLayer = DispLayer;
    memcpy(&stSetVideoLayerAttr.stLayerAttr, pstLayerAttr, sizeof(stSetVideoLayerAttr.stLayerAttr));
    s32Ret = MI_SYSCALL(0, MI_DISP_SET_VIDEO_LAYER_ATTR, &stSetVideoLayerAttr);

    return s32Ret;
}

MI_S32 MI_DISP_GetVideoLayerAttr(MI_DISP_LAYER DispLayer, MI_DISP_VideoLayerAttr_t *pstLayerAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_GetVideoLayerAttr_t stGetVideoLayerAttr;

    if (pstLayerAttr == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stGetVideoLayerAttr, 0, sizeof(MI_DISP_GetVideoLayerAttr_t));
    stGetVideoLayerAttr.DispLayer = DispLayer;
    s32Ret = MI_SYSCALL(0, MI_DISP_GET_VIDEO_LAYER_ATTR, &stGetVideoLayerAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstLayerAttr, &stGetVideoLayerAttr.stLayerAttr, sizeof(stGetVideoLayerAttr.stLayerAttr));
    }

    return s32Ret;
}

MI_S32 MI_DISP_BindVideoLayer(MI_DISP_LAYER DispLayer, MI_DISP_DEV DispDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_BindVideoLayer_t stBindVideoLayer;

    memset(&stBindVideoLayer, 0, sizeof(MI_DISP_BindVideoLayer_t));
    stBindVideoLayer.DispLayer = DispLayer;
    stBindVideoLayer.DispDev = DispDev;
    s32Ret = MI_SYSCALL(0, MI_DISP_BIND_VIDEO_LAYER, &stBindVideoLayer);

    return s32Ret;
}

MI_S32 MI_DISP_UnBindVideoLayer(MI_DISP_LAYER DispLayer, MI_DISP_DEV DispDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_UnBindVideoLayer_t stUnBindVideoLayer;

    memset(&stUnBindVideoLayer, 0, sizeof(MI_DISP_UnBindVideoLayer_t));
    stUnBindVideoLayer.DispLayer = DispLayer;
    stUnBindVideoLayer.DispDev = DispDev;
    s32Ret = MI_SYSCALL(0, MI_DISP_UN_BIND_VIDEO_LAYER, &stUnBindVideoLayer);

    return s32Ret;
}

MI_S32 MI_DISP_SetPlayToleration(MI_DISP_LAYER DispLayer, MI_U32 u32Toleration)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_SetPlayToleration_t stSetPlayToleration;

    memset(&stSetPlayToleration, 0, sizeof(MI_DISP_SetPlayToleration_t));
    stSetPlayToleration.DispLayer = DispLayer;
    stSetPlayToleration.u32Toleration = u32Toleration;
    s32Ret = MI_SYSCALL(0, MI_DISP_SET_PLAY_TOLERATION, &stSetPlayToleration);

    return s32Ret;
}

MI_S32 MI_DISP_GetPlayToleration(MI_DISP_LAYER DispLayer, MI_U32 *pu32Toleration)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_GetPlayToleration_t stGetPlayToleration;

    if (pu32Toleration == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stGetPlayToleration, 0, sizeof(MI_DISP_GetPlayToleration_t));
    stGetPlayToleration.DispLayer = DispLayer;
    s32Ret = MI_SYSCALL(0, MI_DISP_GET_PLAY_TOLERATION, &stGetPlayToleration);
    if (s32Ret == MI_SUCCESS)
    {
        *pu32Toleration = stGetPlayToleration.u32Toleration;
    }

    return s32Ret;
}

MI_S32 MI_DISP_SetVideoLayerAttrBatchBegin(MI_DISP_LAYER DispLayer)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(0, MI_DISP_SET_VIDEO_LAYER_ATTR_BEGIN, &DispLayer);

    return s32Ret;
}

MI_S32 MI_DISP_SetVideoLayerAttrBatchEnd(MI_DISP_LAYER DispLayer)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(0, MI_DISP_SET_VIDEO_LAYER_ATTR_END, &DispLayer);

    return s32Ret;
}

MI_S32 MI_DISP_SetInputPortAttr(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, const MI_DISP_InputPortAttr_t *pstInputPortAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_SetInputPortAttr_t stSetInputPortAttr;

    if (pstInputPortAttr == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    stSetInputPortAttr.DispLayer = DispLayer;
    stSetInputPortAttr.LayerInputPort = LayerInputPort;
    memcpy(&stSetInputPortAttr.stInputPortAttr, pstInputPortAttr, sizeof(stSetInputPortAttr.stInputPortAttr));
    s32Ret = MI_SYSCALL(0, MI_DISP_SET_INPUT_PORT_ATTR, &stSetInputPortAttr);

    return s32Ret;
}

MI_S32 MI_DISP_GetInputPortAttr(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_InputPortAttr_t *pstInputPortAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_GetInputPortAttr_t stGetInputPortAttr;

    if (pstInputPortAttr == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stGetInputPortAttr, 0, sizeof(MI_DISP_GetInputPortAttr_t));
    stGetInputPortAttr.DispLayer = DispLayer;
    stGetInputPortAttr.LayerInputPort = LayerInputPort;
    s32Ret = MI_SYSCALL(0, MI_DISP_GET_INPUT_PORT_ATTR, &stGetInputPortAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstInputPortAttr, &stGetInputPortAttr.stInputPortAttr, sizeof(stGetInputPortAttr.stInputPortAttr));
    }

    return s32Ret;
}

MI_S32 MI_DISP_EnableInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_EnableInputPort_t stEnableInputPort;

    memset(&stEnableInputPort, 0, sizeof(MI_DISP_EnableInputPort_t));
    stEnableInputPort.DispLayer = DispLayer;
    stEnableInputPort.LayerInputPort = LayerInputPort;
    s32Ret = MI_SYSCALL(0, MI_DISP_ENABLE_INPUT_PORT, &stEnableInputPort);

    return s32Ret;
}

MI_S32 MI_DISP_DisableInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_DisableInputPort_t stDisableInputPort;

    memset(&stDisableInputPort, 0, sizeof(MI_DISP_DisableInputPort_t));
    stDisableInputPort.DispLayer = DispLayer;
    stDisableInputPort.LayerInputPort = LayerInputPort;
    s32Ret = MI_SYSCALL(0, MI_DISP_DISABLE_INPUT_PORT, &stDisableInputPort);

    return s32Ret;
}

MI_S32 MI_DISP_SetInputPortDispPos(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, const MI_DISP_Position_t *pstDispPos)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_SetInputPortDispPos_t stSetInputPortDispPos;

    if (pstDispPos == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stSetInputPortDispPos, 0, sizeof(MI_DISP_SetInputPortDispPos_t));
    stSetInputPortDispPos.DispLayer = DispLayer;
    stSetInputPortDispPos.LayerInputPort = LayerInputPort;
    memcpy(&stSetInputPortDispPos.stDispPos, pstDispPos, sizeof(stSetInputPortDispPos.stDispPos));
    s32Ret = MI_SYSCALL(0, MI_DISP_SET_INPUT_PORT_DISP_POS, &stSetInputPortDispPos);

    return s32Ret;
}

MI_S32 MI_DISP_GetInputPortDispPos(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_Position_t *pstDispPos)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_GetInputPortDispPos_t stGetInputPortDispPos;

    if (pstDispPos == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stGetInputPortDispPos, 0, sizeof(MI_DISP_GetInputPortDispPos_t));
    stGetInputPortDispPos.DispLayer = DispLayer;
    stGetInputPortDispPos.LayerInputPort = LayerInputPort;
    s32Ret = MI_SYSCALL(0, MI_DISP_GET_INPUT_PORT_DISP_POS, &stGetInputPortDispPos);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstDispPos, &stGetInputPortDispPos.stDispPos, sizeof(stGetInputPortDispPos.stDispPos));
    }

    return s32Ret;
}

MI_S32 MI_DISP_PauseInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_PauseInputPort_t stPauseInputPort;

    memset(&stPauseInputPort, 0, sizeof(MI_DISP_PauseInputPort_t));
    stPauseInputPort.DispLayer = DispLayer;
    stPauseInputPort.LayerInputPort = LayerInputPort;
    s32Ret = MI_SYSCALL(0, MI_DISP_PAUSE_INPUT_PORT, &stPauseInputPort);

    return s32Ret;
}

MI_S32 MI_DISP_ResumeInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_ResumeInputPort_t stResumeInputPort;

    memset(&stResumeInputPort, 0, sizeof(MI_DISP_ResumeInputPort_t));
    stResumeInputPort.DispLayer = DispLayer;
    stResumeInputPort.LayerInputPort = LayerInputPort;
    s32Ret = MI_SYSCALL(0, MI_DISP_RESUME_INPUT_PORT, &stResumeInputPort);

    return s32Ret;
}

MI_S32 MI_DISP_StepInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_StepInputPort_t stStepInputPort;

    memset(&stStepInputPort, 0, sizeof(MI_DISP_StepInputPort_t));
    stStepInputPort.DispLayer = DispLayer;
    stStepInputPort.LayerInputPort = LayerInputPort;
    s32Ret = MI_SYSCALL(0, MI_DISP_STEP_INPUT_PORT, &stStepInputPort);

    return s32Ret;
}

MI_S32 MI_DISP_ShowInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_ShowInputPort_t stShowInputPort;

    memset(&stShowInputPort, 0, sizeof(MI_DISP_ShowInputPort_t));
    stShowInputPort.DispLayer = DispLayer;
    stShowInputPort.LayerInputPort = LayerInputPort;
    s32Ret = MI_SYSCALL(0, MI_DISP_SHOW_INPUT_PORT, &stShowInputPort);

    return s32Ret;
}

MI_S32 MI_DISP_HideInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_HideInputPort_t stHideInputPort;

    memset(&stHideInputPort, 0, sizeof(MI_DISP_HideInputPort_t));
    stHideInputPort.DispLayer = DispLayer;
    stHideInputPort.LayerInputPort = LayerInputPort;
    s32Ret = MI_SYSCALL(0, MI_DISP_HIDE_INPUT_PORT, &stHideInputPort);

    return s32Ret;
}

MI_S32 MI_DISP_SetInputPortSyncMode(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_SyncMode_e eMode)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_SetInputPortSyncMode_t stSetInputPortSyncMode;

    memset(&stSetInputPortSyncMode, 0, sizeof(MI_DISP_SetInputPortSyncMode_t));
    stSetInputPortSyncMode.DispLayer = DispLayer;
    stSetInputPortSyncMode.LayerInputPort = LayerInputPort;
    stSetInputPortSyncMode.eMode = eMode;
    s32Ret = MI_SYSCALL(0, MI_DISP_SET_INPUT_PORT_SYNC_MODE, &stSetInputPortSyncMode);

    return s32Ret;
}

MI_S32 MI_DISP_QueryInputPortStat(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_QueryChannelStatus_t *pstStatus)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_QueryInputPortStat_t stQueryInputPortStat;

    if (pstStatus == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stQueryInputPortStat, 0, sizeof(MI_DISP_QueryInputPortStat_t));
    stQueryInputPortStat.DispLayer = DispLayer;
    stQueryInputPortStat.LayerInputPort = LayerInputPort;
    s32Ret = MI_SYSCALL(0, MI_DISP_QUERY_INPUT_PORT_STAT, &stQueryInputPortStat);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstStatus, &stQueryInputPortStat.stStatus, sizeof(stQueryInputPortStat.stStatus));
    }

    return s32Ret;
}

MI_S32 MI_DISP_SetZoomInWindow(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_VidWinRect_t *pstZoomRect)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_SetZoomInWindow_t stZoomWindowInfo;

    if (pstZoomRect == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stZoomWindowInfo, 0, sizeof(MI_DISP_SetZoomInWindow_t));
    stZoomWindowInfo.DispLayer = DispLayer;
    stZoomWindowInfo.LayerInputPort = LayerInputPort;
    stZoomWindowInfo.stCropWin = *pstZoomRect;
    s32Ret = MI_SYSCALL(0, MI_DISP_SET_ZOOM_WINDOW, &stZoomWindowInfo);

    return s32Ret;
}

MI_S32 MI_DISP_GetVgaParam(MI_DISP_DEV DispDev, MI_DISP_VgaParam_t *pstVgaParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_GetVgaParam_t stGetVgaParam;

    if (pstVgaParam == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stGetVgaParam, 0, sizeof(MI_DISP_GetVgaParam_t));
    stGetVgaParam.DispDev = DispDev;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DispDev), MI_DISP_GET_VGA_PARAM, &stGetVgaParam);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstVgaParam, &stGetVgaParam.stVgaParam, sizeof(stGetVgaParam.stVgaParam));
    }

    return s32Ret;
}

MI_S32 MI_DISP_SetVgaParam(MI_DISP_DEV DispDev, MI_DISP_VgaParam_t *pstVgaParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_SetVgaParam_t stSetVgaParam;

    if (pstVgaParam == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stSetVgaParam, 0, sizeof(MI_DISP_SetVgaParam_t));
    stSetVgaParam.DispDev = DispDev;
    memcpy(&stSetVgaParam.stVgaParam, pstVgaParam, sizeof(stSetVgaParam.stVgaParam));
    s32Ret = MI_SYSCALL(MI_SOC_ID(DispDev), MI_DISP_SET_VGA_PARAM, &stSetVgaParam);

    return s32Ret;
}

MI_S32 MI_DISP_GetHdmiParam(MI_DISP_DEV DispDev, MI_DISP_HdmiParam_t *pstHdmiParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_GetHdmiParam_t stGetHdmiParam;

    if (pstHdmiParam == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stGetHdmiParam, 0, sizeof(MI_DISP_GetHdmiParam_t));
    stGetHdmiParam.DispDev = DispDev;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DispDev), MI_DISP_GET_HDMI_PARAM, &stGetHdmiParam);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstHdmiParam, &stGetHdmiParam.stHdmiParam, sizeof(stGetHdmiParam.stHdmiParam));
    }

    return s32Ret;
}

MI_S32 MI_DISP_SetHdmiParam(MI_DISP_DEV DispDev, MI_DISP_HdmiParam_t *pstHdmiParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_SetHdmiParam_t stSetHdmiParam;

    if (pstHdmiParam == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stSetHdmiParam, 0, sizeof(MI_DISP_SetHdmiParam_t));
    stSetHdmiParam.DispDev = DispDev;
    memcpy(&stSetHdmiParam.stHdmiParam, pstHdmiParam, sizeof(stSetHdmiParam.stHdmiParam));
    s32Ret = MI_SYSCALL(MI_SOC_ID(DispDev), MI_DISP_SET_HDMI_PARAM, &stSetHdmiParam);

    return s32Ret;
}

MI_S32 MI_DISP_GetLcdParam(MI_DISP_DEV DispDev, MI_DISP_LcdParam_t *pstLcdParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_GetLcdParam_t stGetLcdParam;

    if (pstLcdParam == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stGetLcdParam, 0, sizeof(MI_DISP_GetLcdParam_t));
    stGetLcdParam.DispDev = DispDev;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DispDev), MI_DISP_GET_LCD_PARAM, &stGetLcdParam);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstLcdParam, &stGetLcdParam.stLcdParam, sizeof(stGetLcdParam.stLcdParam));
    }

    return s32Ret;
}

MI_S32 MI_DISP_SetLcdParam(MI_DISP_DEV DispDev, MI_DISP_LcdParam_t *pstLcdParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_SetLcdParam_t stSetLcdParam;

    if (pstLcdParam == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stSetLcdParam, 0, sizeof(MI_DISP_SetLcdParam_t));
    stSetLcdParam.DispDev = DispDev;
    memcpy(&stSetLcdParam.stLcdParam, pstLcdParam, sizeof(stSetLcdParam.stLcdParam));
    s32Ret = MI_SYSCALL(MI_SOC_ID(DispDev), MI_DISP_SET_LCD_PARAM, &stSetLcdParam);

    return s32Ret;
}

MI_S32 MI_DISP_GetCvbsParam(MI_DISP_DEV DispDev, MI_DISP_CvbsParam_t *pstCvbsParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_GetCvbsParam_t stGetCvbsParam;

    if (pstCvbsParam == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stGetCvbsParam, 0, sizeof(MI_DISP_GetCvbsParam_t));
    stGetCvbsParam.DispDev = DispDev;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DispDev), MI_DISP_GET_CVBS_PARAM, &stGetCvbsParam);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstCvbsParam, &stGetCvbsParam.stCvbsParam, sizeof(stGetCvbsParam.stCvbsParam));
    }

    return s32Ret;
}

MI_S32 MI_DISP_SetCvbsParam(MI_DISP_DEV DispDev, MI_DISP_CvbsParam_t *pstCvbsParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_SetCvbsParam_t stSetCvbsParam;

    if (pstCvbsParam == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stSetCvbsParam, 0, sizeof(MI_DISP_SetCvbsParam_t));
    stSetCvbsParam.DispDev = DispDev;
    memcpy(&stSetCvbsParam.stCvbsParam, pstCvbsParam, sizeof(stSetCvbsParam.stCvbsParam));
    s32Ret = MI_SYSCALL(MI_SOC_ID(DispDev), MI_DISP_SET_CVBS_PARAM, &stSetCvbsParam);

    return s32Ret;
}

MI_S32 MI_DISP_ClearInputPortBuffer(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_BOOL bClrAll)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_ClearInportBuff_t stClearInportbuff;

    memset(&stClearInportbuff, 0, sizeof(MI_DISP_ClearInportBuff_t));
    stClearInportbuff.DispLayer = DispLayer;
    stClearInportbuff.LayerInputPort = LayerInputPort;
    stClearInportbuff.bClrAll = bClrAll;
    s32Ret = MI_SYSCALL(0, MI_DISP_CLEAR_INPORT_BUFFER, &stClearInportbuff);

    return s32Ret;
}

MI_S32 MI_DISP_SetVideoLayerRotateMode(MI_DISP_LAYER DispLayer, MI_DISP_RotateConfig_t *pstRotateConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_SetRotateConfig_t stSetRotateConfig;

    if (pstRotateConfig == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stSetRotateConfig, 0, sizeof(MI_DISP_SetRotateConfig_t));
    stSetRotateConfig.DispLayer = DispLayer;
    stSetRotateConfig.stRotateConfig = *pstRotateConfig;
    s32Ret = MI_SYSCALL(0, MI_DISP_SET_VIDEO_LAYER_ROTATE_MODE, &stSetRotateConfig);

    return s32Ret;
}

MI_S32 MI_DISP_DeviceGetColorTempeture(MI_DISP_DEV DispDev, MI_DISP_ColorTemperature_t *pstColorTempInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_GetColorTempInfo_t stGetColorTempInfo;

    if (pstColorTempInfo == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stGetColorTempInfo, 0, sizeof(MI_DISP_GetColorTempInfo_t));
    stGetColorTempInfo.DispDev = DispDev;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DispDev), MI_DISP_GET_COLOR_TEMPERATURE, &stGetColorTempInfo);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstColorTempInfo, &stGetColorTempInfo.stColorTempInfo, sizeof(stGetColorTempInfo.stColorTempInfo));
    }

    return s32Ret;
}

MI_S32 MI_DISP_DeviceSetColorTempeture(MI_DISP_DEV DispDev, MI_DISP_ColorTemperature_t *pstColorTempInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_SetColorTempInfo_t stSetColorTempInfo;

    if (pstColorTempInfo == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stSetColorTempInfo, 0, sizeof(MI_DISP_SetColorTempInfo_t));
    stSetColorTempInfo.DispDev = DispDev;
    memcpy(&stSetColorTempInfo.stColorTempInfo, pstColorTempInfo, sizeof(stSetColorTempInfo.stColorTempInfo));
    s32Ret = MI_SYSCALL(MI_SOC_ID(DispDev), MI_DISP_SET_COLOR_TEMPERATURE, &stSetColorTempInfo);

    return s32Ret;
}

MI_S32 MI_DISP_DeviceSetGammaParam(MI_DISP_DEV DispDev, MI_DISP_GammaParam_t *pstGammaParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_SetGammaParam_t stSetGammaParam;

    if (pstGammaParam == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stSetGammaParam, 0, sizeof(MI_DISP_SetGammaParam_t));
    stSetGammaParam.DispDev = DispDev;
    memcpy(&stSetGammaParam.stGammaParam, pstGammaParam, sizeof(stSetGammaParam.stGammaParam));
    s32Ret = MI_SYSCALL(MI_SOC_ID(DispDev), MI_DISP_SET_GAMMA_PARAM, &stSetGammaParam);

    return s32Ret;
}

MI_S32 MI_DISP_SetWBCSource(MI_DISP_WBC DispWbc, const MI_DISP_WBC_Source_t *pstWbcSource)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_SetWbcSource_t stSetWbcSource;

    if (pstWbcSource == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stSetWbcSource, 0, sizeof(MI_DISP_SetWbcSource_t));
    stSetWbcSource.DispWbc = DispWbc;
    memcpy(&stSetWbcSource.stWbcSource, pstWbcSource, sizeof(stSetWbcSource.stWbcSource));
    s32Ret = MI_SYSCALL(MI_SOC_ID(DispWbc), MI_DISP_SET_WBC_SOURCE, &stSetWbcSource);

    return s32Ret;
}

MI_S32 MI_DISP_GetWBCSource(MI_DISP_WBC DispWbc, MI_DISP_WBC_Source_t *pstWbcSource)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_GetWbcSource_t stGetWbcSource;

    if (pstWbcSource == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stGetWbcSource.stWbcSource, 0, sizeof(stGetWbcSource.stWbcSource));
    stGetWbcSource.DispWbc = DispWbc;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DispWbc), MI_DISP_GET_WBC_SOURCE, &stGetWbcSource);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstWbcSource, &stGetWbcSource.stWbcSource, sizeof(stGetWbcSource.stWbcSource));
    }

    return s32Ret;
}

MI_S32 MI_DISP_SetWBCAttr(MI_DISP_WBC DispWbc, const MI_DISP_WBC_Attr_t *pstWbcAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_SetWbcAttr_t stSetWbcAttr;

    if (pstWbcAttr == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stSetWbcAttr, 0, sizeof(MI_DISP_SetWbcAttr_t));
    stSetWbcAttr.DispWbc = DispWbc;
    memcpy(&stSetWbcAttr.stWbcAttr, pstWbcAttr, sizeof(stSetWbcAttr.stWbcAttr));
    s32Ret = MI_SYSCALL(MI_SOC_ID(DispWbc), MI_DISP_SET_WBC_ATTR, &stSetWbcAttr);

    return s32Ret;
}

MI_S32 MI_DISP_GetWBCAttr(MI_DISP_WBC DispWbc, MI_DISP_WBC_Attr_t *pstWbcAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_GetWbcAttr_t stGetWbcAttr;

    if (pstWbcAttr == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stGetWbcAttr, 0, sizeof(MI_DISP_GetWbcAttr_t));
    stGetWbcAttr.DispWbc = DispWbc;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DispWbc), MI_DISP_GET_WBC_ATTR, &stGetWbcAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstWbcAttr, &stGetWbcAttr.stWbcAttr, sizeof(stGetWbcAttr.stWbcAttr));
    }

    return s32Ret;
}

MI_S32 MI_DISP_EnableWBC(MI_DISP_WBC DispWbc)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_SOC_ID(DispWbc), MI_DISP_WBC_ENABLE, &DispWbc);

    return s32Ret;
}

MI_S32 MI_DISP_DisableWBC(MI_DISP_WBC DispWbc)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_SOC_ID(DispWbc), MI_DISP_WBC_DISABLE, &DispWbc);

    return s32Ret;
}

MI_S32 MI_DISP_InitDev(MI_DISP_InitParam_t *pstInitParam)
{
    return MI_SUCCESS;
}

MI_S32 MI_DISP_DeInitDev(void)
{
    return MI_SUCCESS;
}

MI_S32 MI_DISP_GetCurrentPts(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_U64 *pu64Pts)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_GetPts_t stPts;

    if (pu64Pts == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stPts, 0, sizeof(MI_DISP_GetPts_t));
    stPts.DispLayer = DispLayer;
    stPts.LayerInputPort = LayerInputPort;
    s32Ret = MI_SYSCALL(0, MI_DISP_GET_CURRENT_PTS, &stPts);
    if (s32Ret == MI_SUCCESS)
    {
        *pu64Pts = stPts.u64pts;
    }

    return s32Ret;
}

MI_S32 MI_DISP_SetPowerConfig(MI_DISP_DEV DispDev, MI_DISP_PowerConfig_t *pstPowerCfg)
{
    MI_DISP_SetPowerConfig_t stSetPowerConfig;

    if (pstPowerCfg == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stSetPowerConfig, 0, sizeof(MI_DISP_SetPowerConfig_t));
    stSetPowerConfig.DispDev = DispDev;
    stSetPowerConfig.stPowerConfig = *pstPowerCfg;

    return MI_SYSCALL(MI_SOC_ID(DispDev), MI_DISP_SET_POWER_CONFIG, &stSetPowerConfig);
}

MI_S32 MI_DISP_WriteMipiDsiCmd(MI_DISP_DEV DispDev, MI_DISP_WriteMipiDsiCmd_t *pstWriteMipiDsiCmd)
{
    MI_DISP_SetWriteMipiDsiCmd_t stSetWriteMipiDsiCmd;

    if (pstWriteMipiDsiCmd == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stSetWriteMipiDsiCmd, 0, sizeof(MI_DISP_SetWriteMipiDsiCmd_t));
    stSetWriteMipiDsiCmd.DispDev = DispDev;
    stSetWriteMipiDsiCmd.stWriteMipiDsiCmd = *pstWriteMipiDsiCmd;

    return MI_SYSCALL(MI_SOC_ID(DispDev), MI_DISP_WRITE_MIPI_DSI_CMD, &stSetWriteMipiDsiCmd);
}

MI_S32 MI_DISP_ReadMipiDsiCmd(MI_DISP_DEV DispDev, MI_DISP_ReadMipiDsiCmd_t *pstReadMipiDsiCmd)
{
    MI_DISP_GetReadMipiDsiCmd_t stGetReadMipiDsiCmd;

    if (pstReadMipiDsiCmd == NULL)
    {
        return MI_ERR_DISP_NULL_PTR;
    }

    memset(&stGetReadMipiDsiCmd, 0, sizeof(MI_DISP_GetReadMipiDsiCmd_t));
    stGetReadMipiDsiCmd.DispDev = DispDev;
    stGetReadMipiDsiCmd.stReadMipiDsiCmd = *pstReadMipiDsiCmd;

    return MI_SYSCALL(MI_SOC_ID(DispDev), MI_DISP_READ_MIPI_DSI_CMD, &stGetReadMipiDsiCmd);
}
