#include <linux/module.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/proc_fs.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_common_internal.h"
#include "mi_module.h"
#include "mi_disp_datatype.h"
#include "disp_ioctl.h"
#include "mi_print.h"
#include "mi_sys_debug.h"
#include "mi_disp_impl.h"

static DEFINE_MUTEX(mutex);

static MI_S32 MI_DISP_IOCTL_Enable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_DEV DispDev = *(MI_DISP_DEV *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(68, "<%s> Dev: %d.\n", __func__, DispDev);
    s32Ret = MI_DISP_IMPL_Enable(DispDev);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_Disable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_DEV DispDev = *(MI_DISP_DEV *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(80, "<%s> Dev: %d.\n", __func__, DispDev);
    s32Ret = MI_DISP_IMPL_Disable(DispDev);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_SetPubAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetPubAttr_t *pstSetPubAttr = (MI_DISP_SetPubAttr_t *)ptr;
    MI_DISP_DEV DispDev = pstSetPubAttr->DispDev;
    const MI_DISP_PubAttr_t *pstPubAttr = &pstSetPubAttr->stPubAttr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(94, "<%s> Dev: %d.\n", __func__, DispDev);
    s32Ret = MI_DISP_IMPL_SetPubAttr(DispDev, pstPubAttr);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_GetPubAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetPubAttr_t *pstGetPubAttr = (MI_DISP_GetPubAttr_t *)ptr;
    MI_DISP_DEV DispDev = pstGetPubAttr->DispDev;
    MI_DISP_PubAttr_t *pstPubAttr = &pstGetPubAttr->stPubAttr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(107, "<%s> Dev: %d.\n", __func__, DispDev);
    s32Ret = MI_DISP_IMPL_GetPubAttr(DispDev, pstPubAttr);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_DeviceAttach(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_DeviceAttach_t *pstDeviceAttach = (MI_DISP_DeviceAttach_t *)ptr;
    MI_DISP_DEV DispSrcDev = pstDeviceAttach->DispSrcDev;
    MI_DISP_DEV DispDstDev = pstDeviceAttach->DispDstDev;

    AUTO_LOCK(env, mutex);
    DBG_INFO(121, "<%s> source dev: %d --> dest dev: %d.\n", __func__, DispSrcDev, DispDstDev);
    s32Ret = MI_DISP_IMPL_DeviceAttach(DispSrcDev, DispDstDev);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_DeviceDetach(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_DeviceDetach_t *pstDeviceDetach = (MI_DISP_DeviceDetach_t *)ptr;
    MI_DISP_DEV DispSrcDev = pstDeviceDetach->DispSrcDev;
    MI_DISP_DEV DispDstDev = pstDeviceDetach->DispDstDev;

    AUTO_LOCK(env, mutex);
    DBG_INFO(134, "<%s> source dev: %d  --> dest dev: %d.\n", __func__, DispSrcDev, DispDstDev);
    s32Ret = MI_DISP_IMPL_DeviceDetach(DispSrcDev, DispDstDev);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_EnableVideoLayer(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_LAYER DispLayer = *(MI_DISP_LAYER *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(145, "<%s> layer: %d.\n", __func__, DispLayer);
    s32Ret = MI_DISP_IMPL_EnableVideoLayer(DispLayer);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_DisableVideoLayer(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_LAYER DispLayer = *(MI_DISP_LAYER *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(156, "<%s> layer: %d.\n", __func__, DispLayer);
    s32Ret = MI_DISP_IMPL_DisableVideoLayer(DispLayer);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_SetVideoLayerAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetVideoLayerAttr_t *pstSetVideoLayerAttr = (MI_DISP_SetVideoLayerAttr_t *)ptr;
    MI_DISP_LAYER DispLayer = pstSetVideoLayerAttr->DispLayer;
    const MI_DISP_VideoLayerAttr_t *pstLayerAttr = &pstSetVideoLayerAttr->stLayerAttr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(170, "<%s> layer: %d.\n", __func__, DispLayer);
    s32Ret = MI_DISP_IMPL_SetVideoLayerAttr(DispLayer, pstLayerAttr);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_GetVideoLayerAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetVideoLayerAttr_t *pstGetVideoLayerAttr = (MI_DISP_GetVideoLayerAttr_t *)ptr;
    MI_DISP_LAYER DispLayer = pstGetVideoLayerAttr->DispLayer;
    MI_DISP_VideoLayerAttr_t *pstLayerAttr = &pstGetVideoLayerAttr->stLayerAttr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(184, "<%s> layer: %d.\n", __func__, DispLayer);
    s32Ret = MI_DISP_IMPL_GetVideoLayerAttr(DispLayer, pstLayerAttr);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_BindVideoLayer(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_BindVideoLayer_t *pstBindVideoLayer = (MI_DISP_BindVideoLayer_t *)ptr;
    MI_DISP_LAYER DispLayer = pstBindVideoLayer->DispLayer;
    MI_DISP_DEV DispDev = pstBindVideoLayer->DispDev;

    AUTO_LOCK(env, mutex);
    DBG_INFO(198, "<%s> layer: %d Dev: %d.\n", __func__, DispLayer, DispDev);
    s32Ret = MI_DISP_IMPL_BindVideoLayer(DispLayer, DispDev);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_UnBindVideoLayer(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_UnBindVideoLayer_t *pstUnBindVideoLayer = (MI_DISP_UnBindVideoLayer_t *)ptr;
    MI_DISP_LAYER DispLayer = pstUnBindVideoLayer->DispLayer;
    MI_DISP_DEV DispDev = pstUnBindVideoLayer->DispDev;

    AUTO_LOCK(env, mutex);
    DBG_INFO(212, "<%s> layer: %d dev: %d.\n", __func__, DispLayer, DispDev);
    s32Ret = MI_DISP_IMPL_UnBindVideoLayer(DispLayer, DispDev);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_SetPlayToleration(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetPlayToleration_t *pstSetPlayToleration = (MI_DISP_SetPlayToleration_t *)ptr;
    MI_DISP_LAYER DispLayer = pstSetPlayToleration->DispLayer;
    MI_U32 u32Toleration = pstSetPlayToleration->u32Toleration;

    AUTO_LOCK(env, mutex);
    DBG_INFO(226, "<%s> layer: %d u32Toleration: %d.\n", __func__, DispLayer, u32Toleration);
    s32Ret = MI_DISP_IMPL_SetPlayToleration(DispLayer, u32Toleration);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_GetPlayToleration(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetPlayToleration_t *pstGetPlayToleration = (MI_DISP_GetPlayToleration_t *)ptr;
    MI_DISP_LAYER DispLayer = pstGetPlayToleration->DispLayer;
    MI_U32 *pu32Toleration = &pstGetPlayToleration->u32Toleration;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_DISP_IMPL_GetPlayToleration(DispLayer, pu32Toleration);
    DBG_INFO(241, "<%s> layer: %d u32Toleration: %d.\n", __func__, DispLayer, *pu32Toleration);
    return s32Ret;
}

static MI_S32 mi_disp_ioctl_GetOutputtiming(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetOutputTiming_t *pstOutputTiming = (MI_DISP_GetOutputTiming_t *)ptr;
    MI_DISP_LAYER DispLayer = pstOutputTiming->DispLayer;
    MI_DISP_OutputTiming_e *pOutputTiming = &pstOutputTiming->eOutputTiming;
    MI_DISP_SyncInfo_t *pstSyncInfo = &pstOutputTiming->stSyncInfo;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_DISP_IMPL_GetOutputTiming(DispLayer, pOutputTiming, pstSyncInfo);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_GetScreenFrame(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetScreenFrame_t *pstGetScreenFrame = (MI_DISP_GetScreenFrame_t *)ptr;
    MI_DISP_LAYER DispLayer = pstGetScreenFrame->DispLayer;
    MI_DISP_VideoFrame_t *pstVFrame = &pstGetScreenFrame->stVFrame;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_DISP_IMPL_GetScreenFrame(DispLayer, pstVFrame);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_ReleaseScreenFrame(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_ReleaseScreenFrame_t *pstReleaseScreenFrame = (MI_DISP_ReleaseScreenFrame_t *)ptr;
    MI_DISP_LAYER DispLayer = pstReleaseScreenFrame->DispLayer;
    MI_DISP_VideoFrame_t *pstVFrame = &pstReleaseScreenFrame->stVFrame;

    AUTO_LOCK(env, mutex);
    DBG_INFO(281, "<%s> layer: %d.\n", __func__, DispLayer);
    s32Ret = MI_DISP_IMPL_ReleaseScreenFrame(DispLayer, pstVFrame);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_SetVideoLayerAttrBegin(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_LAYER DispLayer = *(MI_DISP_LAYER *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(293, "<%s> layer: %d.\n", __func__, DispLayer);
    s32Ret = MI_DISP_IMPL_SetVideoLayerAttrBegin(DispLayer);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_SetVideoLayerAttrEnd(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_LAYER DispLayer = *(MI_DISP_LAYER *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(305, "<%s> layer: %d.\n", __func__, DispLayer);
    s32Ret = MI_DISP_IMPL_SetVideoLayerAttrEnd(DispLayer);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_SetInputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetInputPortAttr_t *pstSetInputPortAttr = (MI_DISP_SetInputPortAttr_t *)ptr;
    MI_DISP_LAYER DispLayer = pstSetInputPortAttr->DispLayer;
    MI_DISP_INPUTPORT LayerInputPort = pstSetInputPortAttr->LayerInputPort;
    const MI_DISP_InputPortAttr_t *pstInputPortAttr = &pstSetInputPortAttr->stInputPortAttr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(320, "<%s> layer: %d.\n", __func__, DispLayer);
    s32Ret = MI_DISP_IMPL_SetInputPortAttr(DispLayer, LayerInputPort, pstInputPortAttr);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_GetInputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetInputPortAttr_t *pstGetInputPortAttr = (MI_DISP_GetInputPortAttr_t *)ptr;
    MI_DISP_LAYER DispLayer = pstGetInputPortAttr->DispLayer;
    MI_DISP_INPUTPORT LayerInputPort = pstGetInputPortAttr->LayerInputPort;
    MI_DISP_InputPortAttr_t *pstInputPortAttr = &pstGetInputPortAttr->stInputPortAttr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(335, "<%s> layer: %d input port: %d.\n", __func__, DispLayer, LayerInputPort);
    s32Ret = MI_DISP_IMPL_GetInputPortAttr(DispLayer, LayerInputPort, pstInputPortAttr);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_EnableInputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_EnableInputPort_t *pstEnableInputPort = (MI_DISP_EnableInputPort_t *)ptr;
    MI_DISP_LAYER DispLayer = pstEnableInputPort->DispLayer;
    MI_DISP_INPUTPORT LayerInputPort = pstEnableInputPort->LayerInputPort;

    AUTO_LOCK(env, mutex);
    DBG_INFO(349, "<%s> layer: %d input port: %d.\n", __func__, DispLayer, LayerInputPort);
    s32Ret = MI_DISP_IMPL_EnableInputPort(DispLayer, LayerInputPort);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_DisableInputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_DisableInputPort_t *pstDisableInputPort = (MI_DISP_DisableInputPort_t *)ptr;
    MI_DISP_LAYER DispLayer = pstDisableInputPort->DispLayer;
    MI_DISP_INPUTPORT LayerInputPort = pstDisableInputPort->LayerInputPort;

    AUTO_LOCK(env, mutex);
    DBG_INFO(363, "<%s> layer: %d input port: %d.\n", __func__, DispLayer, LayerInputPort);
    s32Ret = MI_DISP_IMPL_DisableInputPort(DispLayer, LayerInputPort);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_SetInputPortDispPos(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetInputPortDispPos_t *pstSetInputPortDispPos = (MI_DISP_SetInputPortDispPos_t *)ptr;
    MI_DISP_LAYER DispLayer = pstSetInputPortDispPos->DispLayer;
    MI_DISP_INPUTPORT LayerInputPort = pstSetInputPortDispPos->LayerInputPort;
    const MI_DISP_Position_t *pstDispPos = &pstSetInputPortDispPos->stDispPos;

    AUTO_LOCK(env, mutex);
    DBG_INFO(378, "<%s> layer: %d input port: %d.\n", __func__, DispLayer, LayerInputPort);
    s32Ret = MI_DISP_IMPL_SetInputPortDispPos(DispLayer, LayerInputPort, pstDispPos);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_GetInputPortDispPos(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetInputPortDispPos_t *pstGetInputPortDispPos = (MI_DISP_GetInputPortDispPos_t *)ptr;
    MI_DISP_LAYER DispLayer = pstGetInputPortDispPos->DispLayer;
    MI_DISP_INPUTPORT LayerInputPort = pstGetInputPortDispPos->LayerInputPort;
    MI_DISP_Position_t *pstDispPos = &pstGetInputPortDispPos->stDispPos;

    AUTO_LOCK(env, mutex);
    DBG_INFO(393, "<%s> layer: %d input port: %d.\n", __func__, DispLayer, LayerInputPort);
    s32Ret = MI_DISP_IMPL_GetInputPortDispPos(DispLayer, LayerInputPort, pstDispPos);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_PauseInputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_PauseInputPort_t *pstPauseInputPort = (MI_DISP_PauseInputPort_t *)ptr;
    MI_DISP_LAYER DispLayer = pstPauseInputPort->DispLayer;
    MI_DISP_INPUTPORT LayerInputPort = pstPauseInputPort->LayerInputPort;

    AUTO_LOCK(env, mutex);
    DBG_INFO(407, "<%s> layer: %d input port: %d.\n", __func__, DispLayer, LayerInputPort);
    s32Ret = MI_DISP_IMPL_PauseInputPort(DispLayer, LayerInputPort);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_ResumeInputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_ResumeInputPort_t *pstResumeInputPort = (MI_DISP_ResumeInputPort_t *)ptr;
    MI_DISP_LAYER DispLayer = pstResumeInputPort->DispLayer;
    MI_DISP_INPUTPORT LayerInputPort = pstResumeInputPort->LayerInputPort;

    AUTO_LOCK(env, mutex);
    DBG_INFO(421, "<%s> layer: %d input port: %d.\n", __func__, DispLayer, LayerInputPort);
    s32Ret = MI_DISP_IMPL_ResumeInputPort(DispLayer, LayerInputPort);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_StepInputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_StepInputPort_t *pstStepInputPort = (MI_DISP_StepInputPort_t *)ptr;
    MI_DISP_LAYER DispLayer = pstStepInputPort->DispLayer;
    MI_DISP_INPUTPORT LayerInputPort = pstStepInputPort->LayerInputPort;

    AUTO_LOCK(env, mutex);
    DBG_INFO(435, "<%s> layer: %d input port: %d.\n", __func__, DispLayer, LayerInputPort);
    s32Ret = MI_DISP_IMPL_StepInputPort(DispLayer, LayerInputPort);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_ShowInputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_ShowInputPort_t *pstShowInputPort = (MI_DISP_ShowInputPort_t *)ptr;
    MI_DISP_LAYER DispLayer = pstShowInputPort->DispLayer;
    MI_DISP_INPUTPORT LayerInputPort = pstShowInputPort->LayerInputPort;

    AUTO_LOCK(env, mutex);
    DBG_INFO(449, "<%s> layer: %d input port: %d.\n", __func__, DispLayer, LayerInputPort);
    s32Ret = MI_DISP_IMPL_ShowInputPort(DispLayer, LayerInputPort);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_HideInputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_HideInputPort_t *pstHideInputPort = (MI_DISP_HideInputPort_t *)ptr;
    MI_DISP_LAYER DispLayer = pstHideInputPort->DispLayer;
    MI_DISP_INPUTPORT LayerInputPort = pstHideInputPort->LayerInputPort;

    AUTO_LOCK(env, mutex);
    DBG_INFO(463, "<%s> layer: %d input port: %d.\n", __func__, DispLayer, LayerInputPort);
    s32Ret = MI_DISP_IMPL_HideInputPort(DispLayer, LayerInputPort);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_SetInputPortSyncMode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetInputPortSyncMode_t *pstSetInputPortSyncMode = (MI_DISP_SetInputPortSyncMode_t *)ptr;
    MI_DISP_LAYER DispLayer = pstSetInputPortSyncMode->DispLayer;
    MI_DISP_INPUTPORT LayerInputPort = pstSetInputPortSyncMode->LayerInputPort;
    MI_DISP_SyncMode_e eMode = pstSetInputPortSyncMode->eMode;

    AUTO_LOCK(env, mutex);
    DBG_INFO(478, "<%s> layer: %d input port: %d eMode: %d.\n", __func__, DispLayer, LayerInputPort, eMode);
    s32Ret = MI_DISP_IMPL_SetInputPortSyncMode(DispLayer, LayerInputPort, eMode);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_QueryInputPortStat(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_QueryInputPortStat_t *pstQueryInputPortStat = (MI_DISP_QueryInputPortStat_t *)ptr;
    MI_DISP_LAYER DispLayer = pstQueryInputPortStat->DispLayer;
    MI_DISP_INPUTPORT LayerInputPort = pstQueryInputPortStat->LayerInputPort;
    MI_DISP_QueryChannelStatus_t *pstStatus = &pstQueryInputPortStat->stStatus;

    AUTO_LOCK(env, mutex);
    DBG_INFO(493, "<%s> layer: %d input port: %d.\n", __func__, DispLayer, LayerInputPort);
    s32Ret = MI_DISP_IMPL_QueryInputPortStat(DispLayer, LayerInputPort, pstStatus);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_SetZoomInWindow(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetZoomInWindow_t *pstZoomWindow = (MI_DISP_SetZoomInWindow_t *)ptr;
    MI_DISP_LAYER DispLayer = pstZoomWindow->DispLayer;
    MI_DISP_INPUTPORT LayerInputPort = pstZoomWindow->LayerInputPort;
    MI_DISP_VidWinRect_t stCropWin = pstZoomWindow->stCropWin;

    AUTO_LOCK(env, mutex);
    DBG_INFO(508, "<%s> layer: %d input port: %d.\n", __func__, DispLayer, LayerInputPort);
    s32Ret = MI_DISP_IMPL_SetZoomInWindow(DispLayer, LayerInputPort, &stCropWin);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_GetVgaParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetVgaParam_t *pstGetVgaParam = (MI_DISP_GetVgaParam_t *)ptr;
    MI_DISP_DEV DispDev = pstGetVgaParam->DispDev;
    MI_DISP_VgaParam_t *pstVgaParam = &pstGetVgaParam->stVgaParam;

    AUTO_LOCK(env, mutex);
    DBG_INFO(522, "<%s> dev: %d.\n", __func__, DispDev);
    s32Ret = MI_DISP_IMPL_GetVgaParam(DispDev, pstVgaParam);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_SetVgaParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetVgaParam_t *pstSetVgaParam = (MI_DISP_SetVgaParam_t *)ptr;
    MI_DISP_DEV DispDev = pstSetVgaParam->DispDev;
    MI_DISP_VgaParam_t *pstVgaParam = &pstSetVgaParam->stVgaParam;

    AUTO_LOCK(env, mutex);
    DBG_INFO(536, "<%s> dev: %d.\n", __func__, DispDev);
    s32Ret = MI_DISP_IMPL_SetVgaParam(DispDev, pstVgaParam);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_GetHdmiParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetHdmiParam_t *pstGetHdmiParam = (MI_DISP_GetHdmiParam_t *)ptr;
    MI_DISP_DEV DispDev = pstGetHdmiParam->DispDev;
    MI_DISP_HdmiParam_t *pstHdmiParam = &pstGetHdmiParam->stHdmiParam;

    AUTO_LOCK(env, mutex);
    DBG_INFO(550, "<%s> dev: %d.\n", __func__, DispDev);
    s32Ret = MI_DISP_IMPL_GetHdmiParam(DispDev, pstHdmiParam);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_SetHdmiParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetHdmiParam_t *pstSetHdmiParam = (MI_DISP_SetHdmiParam_t *)ptr;
    MI_DISP_DEV DispDev = pstSetHdmiParam->DispDev;
    MI_DISP_HdmiParam_t *pstHdmiParam = &pstSetHdmiParam->stHdmiParam;

    AUTO_LOCK(env, mutex);
    DBG_INFO(564, "<%s> dev: %d.\n", __func__, DispDev);
    s32Ret = MI_DISP_IMPL_SetHdmiParam(DispDev, pstHdmiParam);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_GetLcdParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetLcdParam_t *pstGetLcdParam = (MI_DISP_GetLcdParam_t *)ptr;
    MI_DISP_DEV DispDev = pstGetLcdParam->DispDev;
    MI_DISP_LcdParam_t *pstLcdParam = &pstGetLcdParam->stLcdParam;

    AUTO_LOCK(env, mutex);
    DBG_INFO(578, "<%s> dev: %d.\n", __func__, DispDev);
    s32Ret = MI_DISP_IMPL_GetLcdParam(DispDev, pstLcdParam);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_SetLcdParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetLcdParam_t *pstSetLcdParam = (MI_DISP_SetLcdParam_t *)ptr;
    MI_DISP_DEV DispDev = pstSetLcdParam->DispDev;
    MI_DISP_LcdParam_t *pstLcdParam = &pstSetLcdParam->stLcdParam;

    AUTO_LOCK(env, mutex);
    DBG_INFO(592, "<%s> dev: %d.\n", __func__, DispDev);
    s32Ret = MI_DISP_IMPL_SetLcdParam(DispDev, pstLcdParam);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_GetCvbsParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetCvbsParam_t *pstGetCvbsParam = (MI_DISP_GetCvbsParam_t *)ptr;
    MI_DISP_DEV DispDev = pstGetCvbsParam->DispDev;
    MI_DISP_CvbsParam_t *pstCvbsParam = &pstGetCvbsParam->stCvbsParam;

    AUTO_LOCK(env, mutex);
    DBG_INFO(606, "<%s> dev: %d.\n", __func__, DispDev);
    s32Ret = MI_DISP_IMPL_GetCvbsParam(DispDev, pstCvbsParam);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_SetCvbsParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetCvbsParam_t *pstSetCvbsParam = (MI_DISP_SetCvbsParam_t *)ptr;
    MI_DISP_DEV DispDev = pstSetCvbsParam->DispDev;
    MI_DISP_CvbsParam_t *pstCvbsParam = &pstSetCvbsParam->stCvbsParam;

    AUTO_LOCK(env, mutex);
    DBG_INFO(620, "<%s> dev: %d.\n", __func__, DispDev);
    s32Ret = MI_DISP_IMPL_SetCvbsParam(DispDev, pstCvbsParam);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_ClearInputportBuffer(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_ClearInportBuff_t *pstClearInportBuff = (MI_DISP_ClearInportBuff_t *)ptr;
    MI_DISP_LAYER DispLayer = pstClearInportBuff->DispLayer;
    MI_DISP_INPUTPORT LayerInputPort = pstClearInportBuff->LayerInputPort;

    AUTO_LOCK(env, mutex);
    DBG_INFO(634, "<%s> layer: %d input port: %d \n", __func__, DispLayer, LayerInputPort);
    /* The command of 2020-03 is four bytes shorter and always clears everything. */
    if (env->eFrom == E_MI_COMMON_CALL_FROM_IOCTL && env->u32Cmd == MI_DISP_CLEAR_INPUT_PORT_BUFFER)
    {
        s32Ret = MI_DISP_IMPL_ClearInputPortBuffer(DispLayer, LayerInputPort, pstClearInportBuff->bClrAll, TRUE);
    }
    else
    {
        s32Ret = MI_DISP_IMPL_ClearInputPortBuffer(DispLayer, LayerInputPort, TRUE, FALSE);
    }
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_SetVideoLayerRotateMode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_RotateConfig_t *pstRotateConfig;
    MI_DISP_SetRotateConfig_t *pstSetRotateConfig = (MI_DISP_SetRotateConfig_t *)ptr;
    MI_DISP_LAYER DispLayer = pstSetRotateConfig->DispLayer;

    AUTO_LOCK(env, mutex);
    pstRotateConfig = &pstSetRotateConfig->stRotateConfig;
    DBG_INFO(649, "<%s> layer: %d rotatemode:%d.\n", __func__, DispLayer, pstRotateConfig->eRotateMode);
    s32Ret = MI_DISP_IMPL_SetVideoLayerRotateMode(DispLayer, pstRotateConfig);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_DeviceSetColorTempeture(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetColorTempInfo_t *pstColorTempInfo = (MI_DISP_SetColorTempInfo_t *)ptr;
    MI_DISP_DEV DispDev = pstColorTempInfo->DispDev;
    MI_DISP_ColorTemperature_t *pstColorTempParam = &pstColorTempInfo->stColorTempInfo;

    AUTO_LOCK(env, mutex);
    DBG_INFO(663, "<%s> dev: %d.\n", __func__, DispDev);
    s32Ret = MI_DISP_IMPL_DeviceSetColorTempeture(DispDev, pstColorTempParam);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_DeviceGetColorTempeture(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetColorTempInfo_t *pstColorTempInfo = (MI_DISP_GetColorTempInfo_t *)ptr;
    MI_DISP_DEV DispDev = pstColorTempInfo->DispDev;
    MI_DISP_ColorTemperature_t *pstColorTempParam = &pstColorTempInfo->stColorTempInfo;

    AUTO_LOCK(env, mutex);
    DBG_INFO(677, "<%s> dev: %d.\n", __func__, DispDev);
    s32Ret = MI_DISP_IMPL_DeviceGetColorTempeture(DispDev, pstColorTempParam);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_DeviceSetGammaParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetGammaParam_t *pstSetGammaParam = (MI_DISP_SetGammaParam_t *)ptr;
    MI_DISP_DEV DispDev = pstSetGammaParam->DispDev;
    MI_DISP_GammaParam_t *pstGammaParam = &pstSetGammaParam->stGammaParam;

    AUTO_LOCK(env, mutex);
    DBG_INFO(691, "<%s> dev: %d.\n", __func__, DispDev);
    s32Ret = MI_DISP_IMPL_DeviceSetGammaParam(DispDev, pstGammaParam);
    return s32Ret;
}

static MI_S32 MI_DISP_IOCTL_GetInputPortPts(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DISP_GetInputPortPts_t *pstGetPts = (MI_DISP_GetInputPortPts_t *)ptr;

    AUTO_LOCK(env, mutex);
    return MI_DISP_IMPL_GetInputPortPts(pstGetPts->DispLayer, pstGetPts->LayerInputPort, &pstGetPts->u64Pts);
}

static MI_S32 MI_DISP_IOCTL_DeviceSetPqConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DISP_SetPqConfig_t *pstSetPqConfig = (MI_DISP_SetPqConfig_t *)ptr;

    AUTO_LOCK(env, mutex);
    return MI_DISP_IMPL_DeviceSetPqConfig(pstSetPqConfig->DispDev, pstSetPqConfig->u32PqId);
}

static MI_DEVICE_WrapperFunction_t ioctl_table[] = {
    [0] = MI_DISP_IOCTL_Enable,
    [1] = MI_DISP_IOCTL_Disable,
    [2] = MI_DISP_IOCTL_SetPubAttr,
    [3] = MI_DISP_IOCTL_GetPubAttr,
    [4] = MI_DISP_IOCTL_DeviceAttach,
    [5] = MI_DISP_IOCTL_DeviceDetach,
    [6] = MI_DISP_IOCTL_EnableVideoLayer,
    [7] = MI_DISP_IOCTL_DisableVideoLayer,
    [8] = MI_DISP_IOCTL_SetVideoLayerAttr,
    [9] = MI_DISP_IOCTL_GetVideoLayerAttr,
    [10] = MI_DISP_IOCTL_BindVideoLayer,
    [11] = MI_DISP_IOCTL_UnBindVideoLayer,
    [13] = MI_DISP_IOCTL_SetPlayToleration,
    [14] = MI_DISP_IOCTL_GetPlayToleration,
    [15] = mi_disp_ioctl_GetOutputtiming,
    [16] = MI_DISP_IOCTL_GetScreenFrame,
    [17] = MI_DISP_IOCTL_ReleaseScreenFrame,
    [18] = MI_DISP_IOCTL_SetVideoLayerAttrBegin,
    [19] = MI_DISP_IOCTL_SetVideoLayerAttrEnd,
    [20] = MI_DISP_IOCTL_SetInputPortAttr,
    [21] = MI_DISP_IOCTL_GetInputPortAttr,
    [22] = MI_DISP_IOCTL_EnableInputPort,
    [23] = MI_DISP_IOCTL_DisableInputPort,
    [24] = MI_DISP_IOCTL_SetInputPortDispPos,
    [25] = MI_DISP_IOCTL_GetInputPortDispPos,
    [26] = MI_DISP_IOCTL_PauseInputPort,
    [27] = MI_DISP_IOCTL_ResumeInputPort,
    [28] = MI_DISP_IOCTL_StepInputPort,
    [29] = MI_DISP_IOCTL_ShowInputPort,
    [30] = MI_DISP_IOCTL_HideInputPort,
    [31] = MI_DISP_IOCTL_SetInputPortSyncMode,
    [32] = MI_DISP_IOCTL_QueryInputPortStat,
    [33] = MI_DISP_IOCTL_SetZoomInWindow,
    [34] = MI_DISP_IOCTL_GetVgaParam,
    [35] = MI_DISP_IOCTL_SetVgaParam,
    [36] = MI_DISP_IOCTL_GetHdmiParam,
    [37] = MI_DISP_IOCTL_SetHdmiParam,
    [38] = MI_DISP_IOCTL_GetLcdParam,
    [39] = MI_DISP_IOCTL_SetLcdParam,
    [40] = MI_DISP_IOCTL_GetCvbsParam,
    [41] = MI_DISP_IOCTL_SetCvbsParam,
    [42] = MI_DISP_IOCTL_ClearInputportBuffer,
    [43] = MI_DISP_IOCTL_SetVideoLayerRotateMode,
    [44] = MI_DISP_IOCTL_DeviceSetColorTempeture,
    [45] = MI_DISP_IOCTL_DeviceGetColorTempeture,
    [46] = MI_DISP_IOCTL_DeviceSetGammaParam,
    /* SigmaStar's module of 2023 has these two at 26 and 48 and moved 26..46 up by one. */
    [47] = MI_DISP_IOCTL_GetInputPortPts,
    [48] = MI_DISP_IOCTL_DeviceSetPqConfig,
};

static void mi_disp_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
}

static void mi_disp_process_init(MI_COMMON_Client_t *client)
{
    MI_COMMON_Print("client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_DISP_IMPL_Init();
}

static void mi_disp_process_exit(MI_COMMON_Client_t *client)
{
    MI_COMMON_Print("client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_DISP_IMPL_DeInit();
}

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Mstar");

MI_MODULE_DECLARE(disp, "20200312152001", ioctl_table, ARRAY_SIZE(ioctl_table), mi_disp_insmod, mi_disp_process_init, mi_disp_process_exit);
