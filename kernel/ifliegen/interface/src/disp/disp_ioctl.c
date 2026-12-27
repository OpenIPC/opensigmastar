#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_print.h"
#include "mi_common_process.h"
#include "mi_sys_datatype.h"
#include "mi_disp_datatype.h"
#include "mi_disp_impl_datatype.h"
#include "mi_disp_impl.h"
#include "mi_wbc_impl.h"
#include "disp_init.h"
#include "disp_ioctl.h"
#include "mi_disp_macros.h"

#define MI_DISP_RES_KEY_INIT      0
#define MI_DISP_RES_KEY_DEV       1
#define MI_DISP_RES_KEY_INPUTPORT 2
#define MI_DISP_RES_KEY_LAYER     7
#define MI_DISP_RES_KEY_BIND      10

#define MI_DISP_RES_KEY(type, val) (((MI_U64)(val) << 32) | (type))
#define MI_DISP_RES_KEY_TYPE(key)  ((MI_U32)(key))
#define MI_DISP_RES_KEY_VAL(key)   ((MI_U32)((key) >> 32))

CamOsRwsem_t mi_dispApiCallRwsem;

static MI_S32 _MI_DISP_IOCTL_Enable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_DEV dispDev = *(MI_DISP_DEV *)ptr;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_Enable(dispDev);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
        stResInfo.eModuleId = E_MI_MODULE_ID_DISP;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid = env->pstClient->pid;
        stResInfo.u64Key = MI_DISP_RES_KEY(MI_DISP_RES_KEY_DEV, dispDev);
        if (MI_COMMON_PROCESS_CheckResourceExist(stResInfo.eModuleId, stResInfo.u64Key, stResInfo.s32Pid) != MI_SUCCESS)
        {
            MI_COMMON_PROCESS_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_Disable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_DEV dispDev = *(MI_DISP_DEV *)ptr;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
    AUTO_LOCK(env, mi_dispApiCallRwsem);
    stResInfo.eModuleId = E_MI_MODULE_ID_DISP;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid = env->pstClient->pid;
    stResInfo.u64Key = MI_DISP_RES_KEY(MI_DISP_RES_KEY_DEV, dispDev);
    s32Ret = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(110, "Dev %d is disabled\n", dispDev);
        return MI_ERR_DISP_DEV_NOT_ENABLE;
    }
    s32Ret = MI_DISP_IMPL_Disable(dispDev);
    if (s32Ret != MI_SUCCESS)
    {
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_SetPubAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetPubAttr_t *pstSetPubAttr = (MI_DISP_SetPubAttr_t *)ptr;
    MI_DISP_DEV dispDev = pstSetPubAttr->DispDev;
    const MI_DISP_PubAttr_t *pstPubAttr = &pstSetPubAttr->stPubAttr;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_SetPubAttr(dispDev, pstPubAttr);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
        stResInfo.eModuleId = E_MI_MODULE_ID_DISP;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid = env->pstClient->pid;
        stResInfo.u64Key = MI_DISP_RES_KEY(MI_DISP_RES_KEY_DEV, dispDev);
        if (MI_COMMON_PROCESS_CheckResourceExist(stResInfo.eModuleId, stResInfo.u64Key, stResInfo.s32Pid) != MI_SUCCESS)
        {
            MI_COMMON_PROCESS_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_GetPubAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetPubAttr_t *pstGetPubAttr = (MI_DISP_GetPubAttr_t *)ptr;
    MI_DISP_DEV dispDev = pstGetPubAttr->DispDev;
    MI_DISP_PubAttr_t *pstPubAttr = &pstGetPubAttr->stPubAttr;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_GetPubAttr(dispDev, pstPubAttr);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_SetWBCSource(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetWbcSource_t *pstSetWbcSource = (MI_DISP_SetWbcSource_t *)ptr;
    MI_DISP_WBC dispWbc = pstSetWbcSource->DispWbc;
    const MI_DISP_WBC_Source_t *pstWbcSource = &pstSetWbcSource->stWbcSource;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_WBC_IMPL_SetSource(dispWbc, pstWbcSource);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_GetWBCSource(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetWbcSource_t *pstGetWbcSource = (MI_DISP_GetWbcSource_t *)ptr;
    MI_DISP_WBC dispWbc = pstGetWbcSource->DispWbc;
    MI_DISP_WBC_Source_t *pstWbcSource = &pstGetWbcSource->stWbcSource;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_WBC_IMPL_GetSource(dispWbc, pstWbcSource);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_SetWBCAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetWbcAttr_t *pstSetWbcAttr = (MI_DISP_SetWbcAttr_t *)ptr;
    MI_DISP_WBC dispWbc = pstSetWbcAttr->DispWbc;
    const MI_DISP_WBC_Attr_t *pstWbcAttr = &pstSetWbcAttr->stWbcAttr;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_WBC_IMPL_SetAttr(dispWbc, pstWbcAttr);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_GetWBCAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetWbcAttr_t *pstGetWbcAttr = (MI_DISP_GetWbcAttr_t *)ptr;
    MI_DISP_WBC dispWbc = pstGetWbcAttr->DispWbc;
    MI_DISP_WBC_Attr_t *pstWbcAttr = &pstGetWbcAttr->stWbcAttr;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_WBC_IMPL_GetAttr(dispWbc, pstWbcAttr);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_EnableWBC(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_WBC dispWbc = *(MI_DISP_WBC *)ptr;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_WBC_IMPL_EnableDev(dispWbc);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
        stResInfo.eModuleId = E_MI_MODULE_ID_WBC;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid = env->pstClient->pid;
        stResInfo.u64Key = MI_DISP_RES_KEY(MI_DISP_RES_KEY_DEV, dispWbc);
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_DisableWBC(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_WBC dispWbc = *(MI_DISP_WBC *)ptr;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
    AUTO_LOCK(env, mi_dispApiCallRwsem);
    stResInfo.eModuleId = E_MI_MODULE_ID_WBC;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid = env->pstClient->pid;
    stResInfo.u64Key = MI_DISP_RES_KEY(MI_DISP_RES_KEY_DEV, dispWbc);
    s32Ret = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(245, "Dev %d is disabled\n", dispWbc);
        return MI_ERR_DISP_NOT_PERMIT;
    }
    s32Ret = MI_WBC_IMPL_DisableDev(dispWbc);
    if (s32Ret != MI_SUCCESS)
    {
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_EnableVideoLayer(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_LAYER dispLayer = *(MI_DISP_LAYER *)ptr;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_EnableVideoLayer(dispLayer);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
        stResInfo.eModuleId = E_MI_MODULE_ID_DISP;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_3;
        stResInfo.s32Pid = env->pstClient->pid;
        stResInfo.u64Key = MI_DISP_RES_KEY(MI_DISP_RES_KEY_LAYER, dispLayer);
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_DisableVideoLayer(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_LAYER dispLayer = *(MI_DISP_LAYER *)ptr;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
    AUTO_LOCK(env, mi_dispApiCallRwsem);
    stResInfo.eModuleId = E_MI_MODULE_ID_DISP;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_3;
    stResInfo.s32Pid = env->pstClient->pid;
    stResInfo.u64Key = MI_DISP_RES_KEY(MI_DISP_RES_KEY_LAYER, dispLayer);
    s32Ret = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(294, "Layer %d is disabled\n", dispLayer);
        return MI_ERR_DISP_LAYER_NOT_ENABLE;
    }
    s32Ret = MI_DISP_IMPL_DisableVideoLayer(dispLayer);
    if (s32Ret != MI_SUCCESS)
    {
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_SetVideoLayerAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetVideoLayerAttr_t *pstSetVideoLayerAttr = (MI_DISP_SetVideoLayerAttr_t *)ptr;
    MI_DISP_LAYER dispLayer = pstSetVideoLayerAttr->DispLayer;
    const MI_DISP_VideoLayerAttr_t *pstLayerAttr = &pstSetVideoLayerAttr->stLayerAttr;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_SetVideoLayerAttr(dispLayer, pstLayerAttr);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_GetVideoLayerAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetVideoLayerAttr_t *pstGetVideoLayerAttr = (MI_DISP_GetVideoLayerAttr_t *)ptr;
    MI_DISP_LAYER dispLayer = pstGetVideoLayerAttr->DispLayer;
    MI_DISP_VideoLayerAttr_t *pstLayerAttr = &pstGetVideoLayerAttr->stLayerAttr;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_GetVideoLayerAttr(dispLayer, pstLayerAttr);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_BindVideoLayer(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_BindVideoLayer_t *pstBindVideoLayer = (MI_DISP_BindVideoLayer_t *)ptr;
    MI_DISP_LAYER dispLayer = pstBindVideoLayer->DispLayer;
    MI_DISP_DEV dispDev = pstBindVideoLayer->DispDev;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_BindVideoLayer(dispLayer, dispDev);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
        stResInfo.eModuleId = E_MI_MODULE_ID_DISP;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
        stResInfo.s32Pid = env->pstClient->pid;
        stResInfo.u64Key = MI_DISP_RES_KEY(MI_DISP_RES_KEY_BIND, (dispLayer << 8) | dispDev);
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_UnBindVideoLayer(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_UnBindVideoLayer_t *pstUnBindVideoLayer = (MI_DISP_UnBindVideoLayer_t *)ptr;
    MI_DISP_LAYER dispLayer = pstUnBindVideoLayer->DispLayer;
    MI_DISP_DEV dispDev = pstUnBindVideoLayer->DispDev;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
    AUTO_LOCK(env, mi_dispApiCallRwsem);
    stResInfo.eModuleId = E_MI_MODULE_ID_DISP;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
    stResInfo.s32Pid = env->pstClient->pid;
    stResInfo.u64Key = MI_DISP_RES_KEY(MI_DISP_RES_KEY_BIND, (dispLayer << 8) | dispDev);
    s32Ret = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(371, "Layer %d no bind Dev %d\n", dispLayer, dispDev);
        return MI_ERR_DISP_LAYER_NOT_BIND;
    }
    s32Ret = MI_DISP_IMPL_UnBindVideoLayer(dispLayer, dispDev);
    if (s32Ret != MI_SUCCESS)
    {
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_SetPlayToleration(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetPlayToleration_t *pstSetPlayToleration = (MI_DISP_SetPlayToleration_t *)ptr;
    MI_DISP_LAYER dispLayer = pstSetPlayToleration->DispLayer;
    MI_U32 u32Toleration = pstSetPlayToleration->u32Toleration;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_SetPlayToleration(dispLayer, u32Toleration);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_GetPlayToleration(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetPlayToleration_t *pstGetPlayToleration = (MI_DISP_GetPlayToleration_t *)ptr;
    MI_DISP_LAYER dispLayer = pstGetPlayToleration->DispLayer;
    MI_U32 *pu32Toleration = &pstGetPlayToleration->u32Toleration;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_GetPlayToleration(dispLayer, pu32Toleration);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_GetOutputtiming(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetOutputTiming_t *pstOutputTiming = (MI_DISP_GetOutputTiming_t *)ptr;
    MI_DISP_LAYER dispLayer = pstOutputTiming->DispLayer;
    MI_DISP_OutputTiming_e *pOutputTiming = &pstOutputTiming->eOutputTiming;
    MI_DISP_SyncInfo_t *pstSyncInfo = &pstOutputTiming->stSyncInfo;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_GetOutputTiming(dispLayer, pOutputTiming, pstSyncInfo);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_SetVideoLayerAttrBatchBegin(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_LAYER dispLayer = *(MI_DISP_LAYER *)ptr;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_SetVideoLayerAttrBatchBegin(dispLayer);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
        stResInfo.eModuleId = E_MI_MODULE_ID_DISP;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_5;
        stResInfo.s32Pid = env->pstClient->pid;
        stResInfo.u64Key = MI_DISP_RES_KEY(MI_DISP_RES_KEY_LAYER, dispLayer);
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_SetVideoLayerAttrBatchEnd(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_LAYER dispLayer = *(MI_DISP_LAYER *)ptr;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
    AUTO_LOCK(env, mi_dispApiCallRwsem);
    stResInfo.eModuleId = E_MI_MODULE_ID_DISP;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_5;
    stResInfo.s32Pid = env->pstClient->pid;
    stResInfo.u64Key = MI_DISP_RES_KEY(MI_DISP_RES_KEY_LAYER, dispLayer);
    s32Ret = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(457, "Layer %d batch is't began\n", dispLayer);
        return MI_ERR_DISP_LAYER_NOT_ENABLE;
    }
    s32Ret = MI_DISP_IMPL_SetVideoLayerAttrBatchEnd(dispLayer);
    if (s32Ret != MI_SUCCESS)
    {
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_SetInputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetInputPortAttr_t *pstSetInputPortAttr = (MI_DISP_SetInputPortAttr_t *)ptr;
    MI_DISP_LAYER dispLayer = pstSetInputPortAttr->DispLayer;
    MI_DISP_INPUTPORT layerInputPort = pstSetInputPortAttr->LayerInputPort;
    const MI_DISP_InputPortAttr_t *pstInputPortAttr = &pstSetInputPortAttr->stInputPortAttr;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_SetInputPortAttr(dispLayer, layerInputPort, pstInputPortAttr);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_GetInputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetInputPortAttr_t *pstGetInputPortAttr = (MI_DISP_GetInputPortAttr_t *)ptr;
    MI_DISP_LAYER dispLayer = pstGetInputPortAttr->DispLayer;
    MI_DISP_INPUTPORT layerInputPort = pstGetInputPortAttr->LayerInputPort;
    MI_DISP_InputPortAttr_t *pstInputPortAttr = &pstGetInputPortAttr->stInputPortAttr;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_GetInputPortAttr(dispLayer, layerInputPort, pstInputPortAttr);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_EnableInputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_EnableInputPort_t *pstEnableInputPort = (MI_DISP_EnableInputPort_t *)ptr;
    MI_DISP_LAYER dispLayer = pstEnableInputPort->DispLayer;
    MI_DISP_INPUTPORT layerInputPort = pstEnableInputPort->LayerInputPort;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_EnableInputPort(dispLayer, layerInputPort);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
        stResInfo.eModuleId = E_MI_MODULE_ID_DISP;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_4;
        stResInfo.s32Pid = env->pstClient->pid;
        stResInfo.u64Key = MI_DISP_RES_KEY(MI_DISP_RES_KEY_INPUTPORT, (layerInputPort << 8) | dispLayer);
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_DisableInputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_DisableInputPort_t *pstDisableInputPort = (MI_DISP_DisableInputPort_t *)ptr;
    MI_DISP_LAYER dispLayer = pstDisableInputPort->DispLayer;
    MI_DISP_INPUTPORT layerInputPort = pstDisableInputPort->LayerInputPort;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
    AUTO_LOCK(env, mi_dispApiCallRwsem);
    stResInfo.eModuleId = E_MI_MODULE_ID_DISP;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_4;
    stResInfo.s32Pid = env->pstClient->pid;
    stResInfo.u64Key = MI_DISP_RES_KEY(MI_DISP_RES_KEY_INPUTPORT, (layerInputPort << 8) | dispLayer);
    s32Ret = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(536, "Layer %d Port %d is disabled\n", dispLayer, layerInputPort);
        return MI_ERR_DISP_INPUTPORT_NOT_ENABLE;
    }
    s32Ret = MI_DISP_IMPL_DisableInputPort(dispLayer, layerInputPort);
    if (s32Ret != MI_SUCCESS)
    {
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_SetInputPortDispPos(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetInputPortDispPos_t *pstSetInputPortDispPos = (MI_DISP_SetInputPortDispPos_t *)ptr;
    MI_DISP_LAYER dispLayer = pstSetInputPortDispPos->DispLayer;
    MI_DISP_INPUTPORT layerInputPort = pstSetInputPortDispPos->LayerInputPort;
    const MI_DISP_Position_t *pstDispPos = &pstSetInputPortDispPos->stDispPos;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_SetInputPortDispPos(dispLayer, layerInputPort, pstDispPos);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_GetInputPortDispPos(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetInputPortDispPos_t *pstGetInputPortDispPos = (MI_DISP_GetInputPortDispPos_t *)ptr;
    MI_DISP_LAYER dispLayer = pstGetInputPortDispPos->DispLayer;
    MI_DISP_INPUTPORT layerInputPort = pstGetInputPortDispPos->LayerInputPort;
    MI_DISP_Position_t *pstDispPos = &pstGetInputPortDispPos->stDispPos;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_GetInputPortDispPos(dispLayer, layerInputPort, pstDispPos);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_PauseInputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_PauseInputPort_t *pstPauseInputPort = (MI_DISP_PauseInputPort_t *)ptr;
    MI_DISP_LAYER dispLayer = pstPauseInputPort->DispLayer;
    MI_DISP_INPUTPORT layerInputPort = pstPauseInputPort->LayerInputPort;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_PauseInputPort(dispLayer, layerInputPort);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_ResumeInputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_ResumeInputPort_t *pstResumeInputPort = (MI_DISP_ResumeInputPort_t *)ptr;
    MI_DISP_LAYER dispLayer = pstResumeInputPort->DispLayer;
    MI_DISP_INPUTPORT layerInputPort = pstResumeInputPort->LayerInputPort;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_ResumeInputPort(dispLayer, layerInputPort);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_StepInputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_StepInputPort_t *pstStepInputPort = (MI_DISP_StepInputPort_t *)ptr;
    MI_DISP_LAYER dispLayer = pstStepInputPort->DispLayer;
    MI_DISP_INPUTPORT layerInputPort = pstStepInputPort->LayerInputPort;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_StepInputPort(dispLayer, layerInputPort);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_ShowInputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_ShowInputPort_t *pstShowInputPort = (MI_DISP_ShowInputPort_t *)ptr;
    MI_DISP_LAYER dispLayer = pstShowInputPort->DispLayer;
    MI_DISP_INPUTPORT layerInputPort = pstShowInputPort->LayerInputPort;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_ShowInputPort(dispLayer, layerInputPort);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_HideInputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_HideInputPort_t *pstHideInputPort = (MI_DISP_HideInputPort_t *)ptr;
    MI_DISP_LAYER dispLayer = pstHideInputPort->DispLayer;
    MI_DISP_INPUTPORT layerInputPort = pstHideInputPort->LayerInputPort;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_HideInputPort(dispLayer, layerInputPort);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_SetInputPortSyncMode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetInputPortSyncMode_t *pstSetInputPortSyncMode = (MI_DISP_SetInputPortSyncMode_t *)ptr;
    MI_DISP_LAYER dispLayer = pstSetInputPortSyncMode->DispLayer;
    MI_DISP_INPUTPORT layerInputPort = pstSetInputPortSyncMode->LayerInputPort;
    MI_DISP_SyncMode_e eMode = pstSetInputPortSyncMode->eMode;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_SetInputPortSyncMode(dispLayer, layerInputPort, eMode);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_QueryInputPortStat(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_QueryInputPortStat_t *pstQueryInputPortStat = (MI_DISP_QueryInputPortStat_t *)ptr;
    MI_DISP_LAYER dispLayer = pstQueryInputPortStat->DispLayer;
    MI_DISP_INPUTPORT layerInputPort = pstQueryInputPortStat->LayerInputPort;
    MI_DISP_QueryChannelStatus_t *pstStatus = &pstQueryInputPortStat->stStatus;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_QueryInputPortStat(dispLayer, layerInputPort, pstStatus);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_SetZoomInWindow(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetZoomInWindow_t *pstZoomWindow = (MI_DISP_SetZoomInWindow_t *)ptr;
    MI_DISP_LAYER dispLayer = pstZoomWindow->DispLayer;
    MI_DISP_INPUTPORT layerInputPort = pstZoomWindow->LayerInputPort;
    MI_DISP_VidWinRect_t stCropWin = pstZoomWindow->stCropWin;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_SetZoomInWindow(dispLayer, layerInputPort, &stCropWin);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_GetVgaParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetVgaParam_t *pstGetVgaParam = (MI_DISP_GetVgaParam_t *)ptr;
    MI_DISP_DEV dispDev = pstGetVgaParam->DispDev;
    MI_DISP_VgaParam_t *pstVgaParam = &pstGetVgaParam->stVgaParam;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_GetVgaParam(dispDev, pstVgaParam);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_SetVgaParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetVgaParam_t *pstSetVgaParam = (MI_DISP_SetVgaParam_t *)ptr;
    MI_DISP_DEV dispDev = pstSetVgaParam->DispDev;
    MI_DISP_VgaParam_t *pstVgaParam = &pstSetVgaParam->stVgaParam;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_SetVgaParam(dispDev, pstVgaParam);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_GetHdmiParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetHdmiParam_t *pstGetHdmiParam = (MI_DISP_GetHdmiParam_t *)ptr;
    MI_DISP_DEV dispDev = pstGetHdmiParam->DispDev;
    MI_DISP_HdmiParam_t *pstHdmiParam = &pstGetHdmiParam->stHdmiParam;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_GetHdmiParam(dispDev, pstHdmiParam);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_SetHdmiParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetHdmiParam_t *pstSetHdmiParam = (MI_DISP_SetHdmiParam_t *)ptr;
    MI_DISP_DEV dispDev = pstSetHdmiParam->DispDev;
    MI_DISP_HdmiParam_t *pstHdmiParam = &pstSetHdmiParam->stHdmiParam;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_SetHdmiParam(dispDev, pstHdmiParam);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_GetLcdParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetLcdParam_t *pstGetLcdParam = (MI_DISP_GetLcdParam_t *)ptr;
    MI_DISP_DEV dispDev = pstGetLcdParam->DispDev;
    MI_DISP_LcdParam_t *pstLcdParam = &pstGetLcdParam->stLcdParam;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_GetLcdParam(dispDev, pstLcdParam);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_SetLcdParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetLcdParam_t *pstSetLcdParam = (MI_DISP_SetLcdParam_t *)ptr;
    MI_DISP_DEV dispDev = pstSetLcdParam->DispDev;
    MI_DISP_LcdParam_t *pstLcdParam = &pstSetLcdParam->stLcdParam;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_SetLcdParam(dispDev, pstLcdParam);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_GetCvbsParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetCvbsParam_t *pstGetCvbsParam = (MI_DISP_GetCvbsParam_t *)ptr;
    MI_DISP_DEV dispDev = pstGetCvbsParam->DispDev;
    MI_DISP_CvbsParam_t *pstCvbsParam = &pstGetCvbsParam->stCvbsParam;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_GetCvbsParam(dispDev, pstCvbsParam);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_SetCvbsParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetCvbsParam_t *pstSetCvbsParam = (MI_DISP_SetCvbsParam_t *)ptr;
    MI_DISP_DEV dispDev = pstSetCvbsParam->DispDev;
    MI_DISP_CvbsParam_t *pstCvbsParam = &pstSetCvbsParam->stCvbsParam;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_SetCvbsParam(dispDev, pstCvbsParam);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_ClearInputportBuffer(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_ClearInportBuff_t *pstClearInportBuff = (MI_DISP_ClearInportBuff_t *)ptr;
    MI_DISP_LAYER dispLayer = pstClearInportBuff->DispLayer;
    MI_DISP_INPUTPORT layerInputPort = pstClearInportBuff->LayerInputPort;
    MI_BOOL bClrAll = pstClearInportBuff->bClrAll;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_ClearInputPortBuffer(dispLayer, layerInputPort, bClrAll);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_SetVideoLayerRotateMode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_RotateConfig_t *pstRotateConfig;
    MI_DISP_SetRotateConfig_t *pstSetRotateConfig = (MI_DISP_SetRotateConfig_t *)ptr;
    MI_DISP_LAYER dispLayer = pstSetRotateConfig->DispLayer;

    pstRotateConfig = &pstSetRotateConfig->stRotateConfig;
    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_SetVideoLayerRotateMode(dispLayer, pstRotateConfig);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_DeviceSetColorTempeture(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetColorTempInfo_t *pstColorTempInfo = (MI_DISP_SetColorTempInfo_t *)ptr;
    MI_DISP_DEV dispDev = pstColorTempInfo->DispDev;
    MI_DISP_ColorTemperature_t *pstColorTempParam = &pstColorTempInfo->stColorTempInfo;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_DeviceSetColorTempeture(dispDev, pstColorTempParam);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_DeviceGetColorTempeture(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetColorTempInfo_t *pstColorTempInfo = (MI_DISP_GetColorTempInfo_t *)ptr;
    MI_DISP_DEV dispDev = pstColorTempInfo->DispDev;
    MI_DISP_ColorTemperature_t *pstColorTempParam = &pstColorTempInfo->stColorTempInfo;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_DeviceGetColorTempeture(dispDev, pstColorTempParam);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_DeviceSetGammaParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetGammaParam_t *pstSetGammaParam = (MI_DISP_SetGammaParam_t *)ptr;
    MI_DISP_DEV dispDev = pstSetGammaParam->DispDev;
    MI_DISP_GammaParam_t *pstGammaParam = &pstSetGammaParam->stGammaParam;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_DeviceSetGammaParam(dispDev, pstGammaParam);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_GetCurrentPts(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetPts_t *pstPts = (MI_DISP_GetPts_t *)ptr;
    MI_DISP_LAYER dispLayer = pstPts->DispLayer;
    MI_DISP_INPUTPORT layerInputPort = pstPts->LayerInputPort;
    MI_U64 *pu64pts = &pstPts->u64pts;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_GetCurrentPts(dispLayer, layerInputPort, pu64pts);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_SetPowerConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetPowerConfig_t *pstSetPowerConfig = (MI_DISP_SetPowerConfig_t *)ptr;
    MI_DISP_DEV dispDev = pstSetPowerConfig->DispDev;
    MI_DISP_PowerConfig_t *pstPowerConfig = &pstSetPowerConfig->stPowerConfig;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_SetPowerConfig(dispDev, pstPowerConfig);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_WriteMipiDsiCmd(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_SetWriteMipiDsiCmd_t *pstSetWriteMipiDsiCmd = (MI_DISP_SetWriteMipiDsiCmd_t *)ptr;
    MI_DISP_DEV dispDev = pstSetWriteMipiDsiCmd->DispDev;
    MI_DISP_WriteMipiDsiCmd_t *pstWriteMipiDsiCmd = &pstSetWriteMipiDsiCmd->stWriteMipiDsiCmd;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_WriteMipiDsiCmd(dispDev, pstWriteMipiDsiCmd);
    return s32Ret;
}

static MI_S32 _MI_DISP_IOCTL_ReadMipiDsiCmd(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_DISP_GetReadMipiDsiCmd_t *pstGetReadMipiDsiCmd = (MI_DISP_GetReadMipiDsiCmd_t *)ptr;
    MI_DISP_DEV dispDev = pstGetReadMipiDsiCmd->DispDev;
    MI_DISP_ReadMipiDsiCmd_t *pstReadMipiDsiCmd = &pstGetReadMipiDsiCmd->stReadMipiDsiCmd;

    AUTO_LOCK(env, mi_dispApiCallRwsem);
    s32Ret = MI_DISP_IMPL_ReadMipiDsiCmd(dispDev, pstReadMipiDsiCmd);
    return s32Ret;
}

static MI_DEVICE_IoctlWrapper_t g_ioctlTable[] = {
    {_MI_DISP_IOCTL_Enable, sizeof(MI_DISP_DEV)},
    {_MI_DISP_IOCTL_Disable, sizeof(MI_DISP_DEV)},
    {_MI_DISP_IOCTL_SetPubAttr, sizeof(MI_DISP_SetPubAttr_t)},
    {_MI_DISP_IOCTL_GetPubAttr, sizeof(MI_DISP_GetPubAttr_t)},
    {_MI_DISP_IOCTL_EnableVideoLayer, sizeof(MI_DISP_LAYER)},
    {_MI_DISP_IOCTL_DisableVideoLayer, sizeof(MI_DISP_LAYER)},
    {_MI_DISP_IOCTL_SetVideoLayerAttr, sizeof(MI_DISP_SetVideoLayerAttr_t)},
    {_MI_DISP_IOCTL_GetVideoLayerAttr, sizeof(MI_DISP_GetVideoLayerAttr_t)},
    {_MI_DISP_IOCTL_BindVideoLayer, sizeof(MI_DISP_BindVideoLayer_t)},
    {_MI_DISP_IOCTL_UnBindVideoLayer, sizeof(MI_DISP_UnBindVideoLayer_t)},
    {NULL, 0},
    {_MI_DISP_IOCTL_SetPlayToleration, sizeof(MI_DISP_SetPlayToleration_t)},
    {_MI_DISP_IOCTL_GetPlayToleration, sizeof(MI_DISP_GetPlayToleration_t)},
    {_MI_DISP_IOCTL_GetOutputtiming, sizeof(MI_DISP_GetOutputTiming_t)},
    {_MI_DISP_IOCTL_SetVideoLayerAttrBatchBegin, sizeof(MI_DISP_LAYER)},
    {_MI_DISP_IOCTL_SetVideoLayerAttrBatchEnd, sizeof(MI_DISP_LAYER)},
    {_MI_DISP_IOCTL_SetInputPortAttr, sizeof(MI_DISP_SetInputPortAttr_t)},
    {_MI_DISP_IOCTL_GetInputPortAttr, sizeof(MI_DISP_GetInputPortAttr_t)},
    {_MI_DISP_IOCTL_EnableInputPort, sizeof(MI_DISP_EnableInputPort_t)},
    {_MI_DISP_IOCTL_DisableInputPort, sizeof(MI_DISP_DisableInputPort_t)},
    {_MI_DISP_IOCTL_SetInputPortDispPos, sizeof(MI_DISP_SetInputPortDispPos_t)},
    {_MI_DISP_IOCTL_GetInputPortDispPos, sizeof(MI_DISP_GetInputPortDispPos_t)},
    {_MI_DISP_IOCTL_PauseInputPort, sizeof(MI_DISP_PauseInputPort_t)},
    {_MI_DISP_IOCTL_ResumeInputPort, sizeof(MI_DISP_ResumeInputPort_t)},
    {_MI_DISP_IOCTL_StepInputPort, sizeof(MI_DISP_StepInputPort_t)},
    {_MI_DISP_IOCTL_ShowInputPort, sizeof(MI_DISP_ShowInputPort_t)},
    {_MI_DISP_IOCTL_HideInputPort, sizeof(MI_DISP_HideInputPort_t)},
    {_MI_DISP_IOCTL_SetInputPortSyncMode, sizeof(MI_DISP_SetInputPortSyncMode_t)},
    {_MI_DISP_IOCTL_QueryInputPortStat, sizeof(MI_DISP_QueryInputPortStat_t)},
    {_MI_DISP_IOCTL_SetZoomInWindow, sizeof(MI_DISP_SetZoomInWindow_t)},
    {_MI_DISP_IOCTL_GetVgaParam, sizeof(MI_DISP_GetVgaParam_t)},
    {_MI_DISP_IOCTL_SetVgaParam, sizeof(MI_DISP_SetVgaParam_t)},
    {_MI_DISP_IOCTL_GetHdmiParam, sizeof(MI_DISP_GetHdmiParam_t)},
    {_MI_DISP_IOCTL_SetHdmiParam, sizeof(MI_DISP_SetHdmiParam_t)},
    {_MI_DISP_IOCTL_GetLcdParam, sizeof(MI_DISP_GetLcdParam_t)},
    {_MI_DISP_IOCTL_SetLcdParam, sizeof(MI_DISP_SetLcdParam_t)},
    {_MI_DISP_IOCTL_GetCvbsParam, sizeof(MI_DISP_GetCvbsParam_t)},
    {_MI_DISP_IOCTL_SetCvbsParam, sizeof(MI_DISP_SetCvbsParam_t)},
    {_MI_DISP_IOCTL_ClearInputportBuffer, sizeof(MI_DISP_ClearInportBuff_t)},
    {_MI_DISP_IOCTL_SetVideoLayerRotateMode, sizeof(MI_DISP_SetRotateConfig_t)},
    {_MI_DISP_IOCTL_DeviceSetColorTempeture, sizeof(MI_DISP_SetColorTempInfo_t)},
    {_MI_DISP_IOCTL_DeviceGetColorTempeture, sizeof(MI_DISP_GetColorTempInfo_t)},
    {_MI_DISP_IOCTL_DeviceSetGammaParam, sizeof(MI_DISP_SetGammaParam_t)},
    {_MI_DISP_IOCTL_SetWBCSource, sizeof(MI_DISP_SetWbcSource_t)},
    {_MI_DISP_IOCTL_GetWBCSource, sizeof(MI_DISP_GetWbcSource_t)},
    {_MI_DISP_IOCTL_SetWBCAttr, sizeof(MI_DISP_SetWbcAttr_t)},
    {_MI_DISP_IOCTL_GetWBCAttr, sizeof(MI_DISP_GetWbcAttr_t)},
    {_MI_DISP_IOCTL_EnableWBC, sizeof(MI_DISP_WBC)},
    {_MI_DISP_IOCTL_DisableWBC, sizeof(MI_DISP_WBC)},
    {_MI_DISP_IOCTL_GetCurrentPts, sizeof(MI_DISP_GetPts_t)},
    {_MI_DISP_IOCTL_SetPowerConfig, sizeof(MI_DISP_SetPowerConfig_t)},
    {_MI_DISP_IOCTL_WriteMipiDsiCmd, sizeof(MI_DISP_SetWriteMipiDsiCmd_t)},
    {_MI_DISP_IOCTL_ReadMipiDsiCmd, sizeof(MI_DISP_GetReadMipiDsiCmd_t)},
};

static MI_S32 _MI_DISP_IOCTL_FreeResource(MI_COMMON_PROCESS_ResourceInfo_t *pstResInfo)
{
    MI_DISP_DEV dispDev;
    MI_DISP_LAYER dispLayer;
    MI_DISP_INPUTPORT layerInputPort;
    MI_DISP_WBC dispWbc;

    if (pstResInfo->eModuleId != E_MI_MODULE_ID_DISP && pstResInfo->eModuleId != E_MI_MODULE_ID_WBC)
    {
        DBG_INFO(954, "It is't self. eModuleId: %d\n", pstResInfo->eModuleId);
        return -1;
    }
    if (pstResInfo->eModuleId == E_MI_MODULE_ID_DISP)
    {
        switch (pstResInfo->eProcessLevel)
        {
            case E_MI_COMMON_RESOURCE_LEVEL_5:
                if (MI_DISP_RES_KEY_TYPE(pstResInfo->u64Key) == MI_DISP_RES_KEY_LAYER)
                {
                    dispLayer = MI_DISP_RES_KEY_VAL(pstResInfo->u64Key);
                    MI_DISP_IMPL_SetVideoLayerAttrBatchEnd(dispLayer);
                }
                break;
            case E_MI_COMMON_RESOURCE_LEVEL_4:
                if (MI_DISP_RES_KEY_TYPE(pstResInfo->u64Key) == MI_DISP_RES_KEY_INPUTPORT)
                {
                    dispLayer = MI_DISP_RES_KEY_VAL(pstResInfo->u64Key) & 0xFF;
                    layerInputPort = (MI_DISP_RES_KEY_VAL(pstResInfo->u64Key) >> 8) & 0xFF;
                    MI_DISP_IMPL_DisableInputPort(dispLayer, layerInputPort);
                }
                break;
            case E_MI_COMMON_RESOURCE_LEVEL_3:
                if (MI_DISP_RES_KEY_TYPE(pstResInfo->u64Key) == MI_DISP_RES_KEY_LAYER)
                {
                    dispLayer = MI_DISP_RES_KEY_VAL(pstResInfo->u64Key);
                    MI_DISP_IMPL_DisableVideoLayer(dispLayer);
                }
                break;
            case E_MI_COMMON_RESOURCE_LEVEL_2:
                if (MI_DISP_RES_KEY_TYPE(pstResInfo->u64Key) == MI_DISP_RES_KEY_BIND)
                {
                    dispDev = MI_DISP_RES_KEY_VAL(pstResInfo->u64Key) & 0xFF;
                    dispLayer = (MI_DISP_RES_KEY_VAL(pstResInfo->u64Key) >> 8) & 0xFF;
                    MI_DISP_IMPL_UnBindVideoLayer(dispLayer, dispDev);
                }
                break;
            case E_MI_COMMON_RESOURCE_LEVEL_1:
                if (MI_DISP_RES_KEY_TYPE(pstResInfo->u64Key) == MI_DISP_RES_KEY_DEV)
                {
                    dispDev = MI_DISP_RES_KEY_VAL(pstResInfo->u64Key);
                    MI_DISP_IMPL_Disable(dispDev);
                }
                break;
            case E_MI_COMMON_RESOURCE_LEVEL_0:
                if (MI_DISP_RES_KEY_TYPE(pstResInfo->u64Key) == MI_DISP_RES_KEY_INIT)
                {
                    MI_DISP_IMPL_DeInit();
                }
                break;
            default:
                DBG_INFO(1018, "UnKnown res level: %d\n", pstResInfo->eProcessLevel);
                break;
        }
    }
    else
    {
        switch (pstResInfo->eProcessLevel)
        {
            case E_MI_COMMON_RESOURCE_LEVEL_1:
                if (MI_DISP_RES_KEY_TYPE(pstResInfo->u64Key) == MI_DISP_RES_KEY_DEV)
                {
                    dispWbc = MI_DISP_RES_KEY_VAL(pstResInfo->u64Key);
                    MI_WBC_IMPL_DisableDev(dispWbc);
                }
                break;
            default:
                DBG_INFO(1036, "UnKnown res level: %d\n", pstResInfo->eProcessLevel);
                break;
        }
    }
    DBG_INFO(1041, "Free Res. Level %d, key: 0x%llx\n", pstResInfo->eProcessLevel, pstResInfo->u64Key);
    MI_COMMON_PROCESS_DelResource(pstResInfo);
    return MI_SUCCESS;
}

static CamOsTsem_t g_miDispProcessConnect;

static void mi_disp_insmod(const char *name)
{
    CamOsTsemInit(&g_miDispProcessConnect, 1);
    DISP_MODULE_DeviceInit();
    MI_DISP_IMPL_Insmod();
    CamOsPrintf("module [%s] init\n", name);
}

static void mi_disp_rmmod(const char *name)
{
    MI_DISP_IMPL_Rmmod();
    DISP_MODULE_DeviceDeInit();
    CamOsTsemDeinit(&g_miDispProcessConnect);
    CamOsPrintf("module [%s] deinit\n", name);
}

static void mi_disp_process_init(MI_COMMON_Client_t *client)
{
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
    CamOsTsemDown(&g_miDispProcessConnect);
    CamOsPrintf("\0015client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_DISP_IMPL_Init();
    stResInfo.eModuleId = E_MI_MODULE_ID_DISP;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.s32Pid = client->pid;
    stResInfo.u64Key = MI_DISP_RES_KEY(MI_DISP_RES_KEY_INIT, 0);
    MI_COMMON_PROCESS_AddResource(&stResInfo);
    CamOsTsemUp(&g_miDispProcessConnect);
}

static void mi_disp_process_exit(MI_COMMON_Client_t *client)
{
    CamOsTsemDown(&g_miDispProcessConnect);
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_PROCESS_Exit(E_MI_MODULE_ID_WBC, client->pid, _MI_DISP_IOCTL_FreeResource);
    MI_COMMON_PROCESS_Exit(E_MI_MODULE_ID_DISP, client->pid, _MI_DISP_IOCTL_FreeResource);
    CamOsTsemUp(&g_miDispProcessConnect);
}

MI_MODULE_IOCTL_DEFINE(disp, E_MI_MODULE_ID_DISP, mi_dispApiCallRwsem, g_ioctlTable, mi_disp_process_init, mi_disp_process_exit,
                       mi_disp_insmod, mi_disp_rmmod, NULL, NULL, NULL, NULL);
