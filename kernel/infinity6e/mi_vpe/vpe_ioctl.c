#include <linux/module.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>

#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_vpe_datatype.h"
#include "mhal_vpe.h"
#include "mi_sys_internal.h"
#include "mi_vpe_impl_internal.h"
#include "vpe_ioctl.h"
#include "mi_vpe_impl.h"
#include "mi_module.h"
#include "mi_print.h"

static DEFINE_MUTEX(mutex);

static MI_S32 MI_VPE_IOCTL_CreateChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_CreateChannel_t *pstCreateChannel = (MI_VPE_CreateChannel_t *)ptr;
    MI_VPE_CHANNEL VpeCh = pstCreateChannel->VpeCh;
    MI_VPE_Internal_ChnAttr_t *pstVpeChAttr = (MI_VPE_Internal_ChnAttr_t *)&pstCreateChannel->stVpeChAttr;

    CamOsPrintf("ioc eRunningMode=%d\n", pstVpeChAttr->eRunningMode);
    AUTO_LOCK(env, mutex);
    DBG_INFO(67, "<%s> Ch: %d.\n", __func__, VpeCh);
    s32Ret = MI_VPE_IMPL_CreateChannel(VpeCh, pstVpeChAttr);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_DestroyChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_CHANNEL VpeCh = *(MI_VPE_CHANNEL *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(78, "<%s> Ch: %d.\n", __func__, VpeCh);
    s32Ret = MI_VPE_IMPL_DestroyChannel(VpeCh);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_GetChannelAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_GetChannelAttr_t *pstGetChannelAttr = (MI_VPE_GetChannelAttr_t *)ptr;
    MI_VPE_CHANNEL VpeCh = pstGetChannelAttr->VpeCh;
    MI_VPE_ChannelAttr_t *pstVpeChAttr = &pstGetChannelAttr->stVpeChAttr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(91, "<%s> Ch: %d.\n", __func__, VpeCh);
    s32Ret = MI_VPE_IMPL_GetChannelAttr(VpeCh, pstVpeChAttr);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_SetChannelAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_SetChannelAttr_t *pstSetChannelAttr = (MI_VPE_SetChannelAttr_t *)ptr;
    MI_VPE_CHANNEL VpeCh = pstSetChannelAttr->VpeCh;
    MI_VPE_ChannelAttr_t *pstVpeChAttr = &pstSetChannelAttr->stVpeChAttr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(105, "<%s> Ch: %d.\n", __func__, VpeCh);
    s32Ret = MI_VPE_IMPL_SetChannelAttr(VpeCh, pstVpeChAttr);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_StartChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_CHANNEL VpeCh = *(MI_VPE_CHANNEL *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(116, "<%s> Ch: %d.\n", __func__, VpeCh);
    s32Ret = MI_VPE_IMPL_StartChannel(VpeCh);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_StopChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_CHANNEL VpeCh = *(MI_VPE_CHANNEL *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(127, "<%s> Ch: %d.\n", __func__, VpeCh);
    s32Ret = MI_VPE_IMPL_StopChannel(VpeCh);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_SetChannelParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_SetChannelParam_t *pstSetChannelParam = (MI_VPE_SetChannelParam_t *)ptr;
    MI_VPE_CHANNEL VpeCh = pstSetChannelParam->VpeCh;
    MI_VPE_ChannelPara_t *pstVpeParam = &pstSetChannelParam->stVpeParam;

    AUTO_LOCK(env, mutex);
    DBG_INFO(141, "<%s> Ch: %d.\n", __func__, VpeCh);
    s32Ret = MI_VPE_IMPL_SetChannelParam(VpeCh, pstVpeParam);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_GetChannelParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_GetChannelParam_t *pstGetChannelParam = (MI_VPE_GetChannelParam_t *)ptr;
    MI_VPE_CHANNEL VpeCh = pstGetChannelParam->VpeCh;
    MI_VPE_ChannelPara_t *pstVpeParam = &pstGetChannelParam->stVpeParam;

    AUTO_LOCK(env, mutex);
    DBG_INFO(155, "<%s> Ch: %d.\n", __func__, VpeCh);
    s32Ret = MI_VPE_IMPL_GetChannelParam(VpeCh, pstVpeParam);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_SetChannelCrop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_SetChannelCrop_t *pstSetChannelCrop = (MI_VPE_SetChannelCrop_t *)ptr;
    MI_VPE_CHANNEL VpeCh = pstSetChannelCrop->VpeCh;
    MI_SYS_WindowRect_t *pstCropInfo = &pstSetChannelCrop->stCropInfo;

    AUTO_LOCK(env, mutex);
    DBG_INFO(169, "<%s> Ch: %d.\n", __func__, VpeCh);
    s32Ret = MI_VPE_IMPL_SetChannelCrop(VpeCh, pstCropInfo);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_GetChannelCrop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_GetChannelCrop_t *pstGetChannelCrop = (MI_VPE_GetChannelCrop_t *)ptr;
    MI_VPE_CHANNEL VpeCh = pstGetChannelCrop->VpeCh;
    MI_SYS_WindowRect_t *pstCropInfo = &pstGetChannelCrop->stCropInfo;

    AUTO_LOCK(env, mutex);
    DBG_INFO(183, "<%s> Ch: %d.\n", __func__, VpeCh);
    s32Ret = MI_VPE_IMPL_GetChannelCrop(VpeCh, pstCropInfo);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_GetChannelRegionLuma(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_GetChannelRegionLuma_t *pstGetChannelRegionLuma = (MI_VPE_GetChannelRegionLuma_t *)ptr;
    MI_VPE_CHANNEL VpeCh = pstGetChannelRegionLuma->VpeCh;
    MI_VPE_RegionInfo_t stRegionInfo;
    MI_U32 *pu32LumaData = pstGetChannelRegionLuma->au32LumaData;
    MI_S32 s32MilliSec = pstGetChannelRegionLuma->s32MilliSec;

    stRegionInfo.pstWinRect = pstGetChannelRegionLuma->astWinRect;
    stRegionInfo.u32RegionNum = pstGetChannelRegionLuma->u32RegionNum;
    AUTO_LOCK(env, mutex);
    DBG_INFO(201, "<%s> Ch: %d.\n", __func__, VpeCh);
    s32Ret = MI_VPE_IMPL_GetChannelRegionLuma(VpeCh, &stRegionInfo, pu32LumaData, s32MilliSec);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_SetChannelRotation(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_SetChannelRotation_t *pstSetChannelRotation = (MI_VPE_SetChannelRotation_t *)ptr;
    MI_VPE_CHANNEL VpeCh = pstSetChannelRotation->VpeCh;
    MI_SYS_Rotate_e eType = pstSetChannelRotation->eType;

    AUTO_LOCK(env, mutex);
    DBG_INFO(215, "<%s> Ch: %d eType: %d.\n", __func__, VpeCh, eType);
    s32Ret = MI_VPE_IMPL_SetChannelRotation(VpeCh, eType);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_GetChannelRotation(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_GetChannelRotation_t *pstGetChannelRotation = (MI_VPE_GetChannelRotation_t *)ptr;
    MI_VPE_CHANNEL VpeCh = pstGetChannelRotation->VpeCh;
    MI_SYS_Rotate_e *pType = &pstGetChannelRotation->Type;

    AUTO_LOCK(env, mutex);
    DBG_INFO(229, "<%s> Ch: %d.\n", __func__, VpeCh);
    s32Ret = MI_VPE_IMPL_GetChannelRotation(VpeCh, pType);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_GetSubChnId(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_GetSubChnId_t *pstGetSubChnId = (MI_VPE_GetSubChnId_t *)ptr;
    MI_VPE_CHANNEL VpeMainChn = pstGetSubChnId->VpeMainChn;
    MI_VPE_SensorChannel_e eSensorBindId = pstGetSubChnId->eSensorBindId;
    MI_VPE_CHANNEL *pVpeSubChn = &pstGetSubChnId->VpeSubChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VPE_IMPL_GetSubChnId(VpeMainChn, eSensorBindId, pVpeSubChn);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_EnablePort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_EnablePort_t *pstEnablePort = (MI_VPE_EnablePort_t *)ptr;
    MI_VPE_CHANNEL VpeCh = pstEnablePort->VpeCh;
    MI_VPE_PORT VpePort = pstEnablePort->VpePort;

    AUTO_LOCK(env, mutex);
    DBG_INFO(255, "<%s> Ch: %d Port: %d.\n", __func__, VpeCh, VpePort);
    s32Ret = MI_VPE_IMPL_EnablePort(VpeCh, VpePort);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_DisablePort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_DisablePort_t *pstDisablePort = (MI_VPE_DisablePort_t *)ptr;
    MI_VPE_CHANNEL VpeCh = pstDisablePort->VpeCh;
    MI_VPE_PORT VpePort = pstDisablePort->VpePort;

    AUTO_LOCK(env, mutex);
    DBG_INFO(269, "<%s> Ch: %d Port: %d.\n", __func__, VpeCh, VpePort);
    s32Ret = MI_VPE_IMPL_DisablePort(VpeCh, VpePort);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_SetPortMode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_SetPortMode_t *pstSetPortMode = (MI_VPE_SetPortMode_t *)ptr;
    MI_VPE_CHANNEL VpeCh = pstSetPortMode->VpeCh;
    MI_VPE_PORT VpePort = pstSetPortMode->VpePort;
    MI_VPE_PortMode_t *pstVpeMode = &pstSetPortMode->stVpeMode;

    AUTO_LOCK(env, mutex);
    DBG_INFO(283, "<%s> Ch: %d Port: %d.\n", __func__, VpeCh, VpePort);
    s32Ret = MI_VPE_IMPL_SetPortMode(VpeCh, VpePort, pstVpeMode);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_GetPortMode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_GetPortMode_t *pstGetPortMode = (MI_VPE_GetPortMode_t *)ptr;
    MI_VPE_CHANNEL VpeCh = pstGetPortMode->VpeCh;
    MI_VPE_PORT VpePort = pstGetPortMode->VpePort;
    MI_VPE_PortMode_t *pstVpeMode = &pstGetPortMode->stVpeMode;

    AUTO_LOCK(env, mutex);
    DBG_INFO(298, "<%s> Ch: %d Port: %d.\n", __func__, VpeCh, VpePort);
    s32Ret = MI_VPE_IMPL_GetPortMode(VpeCh, VpePort, pstVpeMode);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_SetIspApiData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_IspApiData_t *pstSetIspData = (MI_VPE_IspApiData_t *)ptr;
    MI_U8 *pVirData = pstSetIspData->pVirData;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VPE_IMPL_SetIspApiData(&pstSetIspData->stIspApiDataHeader, pVirData);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_GetIspApiData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_IspApiData_t *pstGetIspData = (MI_VPE_IspApiData_t *)ptr;
    void *pvirData = pstGetIspData->pVirData;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VPE_IMPL_GetIspApiData(&pstGetIspData->stIspApiDataHeader, pvirData);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_SetPortCrop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_SetPortCrop_t *pstSetPortCrop = (MI_VPE_SetPortCrop_t *)ptr;
    MI_VPE_CHANNEL VpeCh = pstSetPortCrop->VpeCh;
    MI_VPE_PORT VpePort = pstSetPortCrop->VpePort;
    MI_SYS_WindowRect_t *pstOutCropInfo = &pstSetPortCrop->stOutCropInfo;

    AUTO_LOCK(env, mutex);
    DBG_INFO(338, "<%s> Ch: %d Port: %d.\n", __func__, VpeCh, VpePort);
    s32Ret = MI_VPE_IMPL_SetPortCrop(VpeCh, VpePort, pstOutCropInfo);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_GetPortCrop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_GetPortCrop_t *pstGetPortCrop = (MI_VPE_GetPortCrop_t *)ptr;
    MI_VPE_CHANNEL VpeCh = pstGetPortCrop->VpeCh;
    MI_VPE_PORT VpePort = pstGetPortCrop->VpePort;
    MI_SYS_WindowRect_t *pstOutCropInfo = &pstGetPortCrop->stOutCropInfo;

    AUTO_LOCK(env, mutex);
    DBG_INFO(353, "<%s> Ch: %d Port: %d.\n", __func__, VpeCh, VpePort);
    s32Ret = MI_VPE_IMPL_GetPortCrop(VpeCh, VpePort, pstOutCropInfo);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_SetPortPosition(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_PortPosition_t *pstPortPosition = (MI_VPE_PortPosition_t *)ptr;
    MI_VPE_CHANNEL VpeCh = pstPortPosition->VpeCh;
    MI_VPE_PORT VpePort = pstPortPosition->VpePort;
    MI_SYS_WindowRect_t *pstPortPositionInfo = &pstPortPosition->stPortPositionInfo;

    AUTO_LOCK(env, mutex);
    DBG_INFO(368, "<%s> Ch: %d Port: %d.\n", __func__, VpeCh, VpePort);
    s32Ret = MI_VPE_IMPL_SetPortShowPosition(VpeCh, VpePort, pstPortPositionInfo);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_GetPortPosition(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_PortPosition_t *pstPortPosition = (MI_VPE_PortPosition_t *)ptr;
    MI_VPE_CHANNEL VpeCh = pstPortPosition->VpeCh;
    MI_VPE_PORT VpePort = pstPortPosition->VpePort;
    MI_SYS_WindowRect_t *pstPortPositionInfo = &pstPortPosition->stPortPositionInfo;

    AUTO_LOCK(env, mutex);
    DBG_INFO(383, "<%s> Ch: %d Port: %d.\n", __func__, VpeCh, VpePort);
    s32Ret = MI_VPE_IMPL_GetPortShowPosition(VpeCh, VpePort, pstPortPositionInfo);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_SkipFrame(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_SkipFrame_t *pstSkipFrame = (MI_VPE_SkipFrame_t *)ptr;
    MI_VPE_CHANNEL VpeCh = pstSkipFrame->VpeCh;
    MI_U32 u32SkipFrameNum = pstSkipFrame->u32SkipFrameNum;

    AUTO_LOCK(env, mutex);
    DBG_INFO(397, "<%s> Ch: %d.\n", __func__, VpeCh);
    s32Ret = MI_VPE_IMPL_SkipFrame(VpeCh, u32SkipFrameNum);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_Alloc_IspDataBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_AllocIspData_t *pstIspDataBuf = (MI_VPE_AllocIspData_t *)ptr;
    MI_U32 u32Size = pstIspDataBuf->u32Size;
    void *pVirAddr = NULL;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VPE_IMPL_Alloc_IspDataBuf(u32Size, &pVirAddr);
    pstIspDataBuf->pUserVirAddr = pVirAddr;

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_Free_IspDataBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_FreeIspData_t *pstVpeIspFreeData = (MI_VPE_FreeIspData_t *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(425, "<%s>\n", __func__);
    s32Ret = MI_VPE_IMPL_Free_IspDataBuf(pstVpeIspFreeData->pUserVirAddr);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_LDCBegViewConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_CHANNEL VpeCh = *(MI_VPE_CHANNEL *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(437, "<%s> Ch: %d.\n", __func__, VpeCh);
    s32Ret = MI_VPE_IMPL_LDCBegViewConfig(VpeCh);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_LDCEndViewConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_CHANNEL VpeCh = *(MI_VPE_CHANNEL *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(448, "<%s> Ch: %d.\n", __func__, VpeCh);
    s32Ret = MI_VPE_IMPL_LDCEndViewConfig(VpeCh);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_LDCSetViewConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_SetConfig_t *pstSetViewCfg = (MI_VPE_SetConfig_t *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(460, "<%s> Ch: %d.\n", __func__, pstSetViewCfg->chnId);
    s32Ret = MI_VPE_IMPL_LDCSetViewConfig(pstSetViewCfg->chnId, pstSetViewCfg->pConfAddr, pstSetViewCfg->u32Size);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_LDCSetBatchViewConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_SetBatchViewConfig_t *pstSetBatchViewCfg = (MI_VPE_SetBatchViewConfig_t *)ptr;
    MI_VPE_LdcConfig_t *pstViewCfg;

    if (pstSetBatchViewCfg->u32CfgNum > PAGE_SIZE)
        return MI_ERR_VPE_ILLEGAL_PARAM;
    pstViewCfg = CamOsMemAlloc(pstSetBatchViewCfg->u32CfgNum * sizeof(MI_VPE_LdcConfig_t));
    if (!pstViewCfg)
    {
        DBG_ERR(476, "failed to Alloc Mem\n");
        return MI_ERR_VPE_NOMEM;
    }

    AUTO_LOCK(env, mutex);
    DBG_INFO(481, "<%s> Ch: %d.\n", __func__, pstSetBatchViewCfg->chnId);
    if (CamOsCopyFromUpperLayer(pstViewCfg, pstSetBatchViewCfg->pstViewCfg, pstSetBatchViewCfg->u32CfgNum * sizeof(MI_VPE_LdcConfig_t)))
    {
        CamOsMemRelease(pstViewCfg);
        return MI_ERR_VPE_ILLEGAL_PARAM;
    }
    s32Ret = MI_VPE_IMPL_LDCSetBatchViewConfig(pstSetBatchViewCfg->chnId, pstViewCfg, pstSetBatchViewCfg->u32CfgNum);
    CamOsMemRelease(pstViewCfg);

    return s32Ret;
}

MI_S32 MI_VPE_IOCTL_CallBackTask_Register(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_CallBackParam_t *pstCallBackParam = (MI_VPE_CallBackParam_t *)ptr;
    MI_VPE_InternalCallBackParam_t stInternalCBParam;

    memset(&stInternalCBParam, 0, sizeof(MI_VPE_InternalCallBackParam_t));
    /* a function of the kernel, not for programs */
    if (env && env->eFrom == E_MI_COMMON_CALL_FROM_IOCTL)
        return MI_ERR_VPE_NOT_SUPPORT;
    AUTO_LOCK(env, mutex);
    memcpy(&stInternalCBParam.stCallBackParam, pstCallBackParam, sizeof(MI_VPE_CallBackParam_t));
    s32Ret = MI_VPE_IMPL_CallBackTask_Register(&stInternalCBParam);

    return s32Ret;
}

MI_S32 MI_VPE_IOCTL_CallBackTask_Unregister(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_CallBackParam_t *pstCallBackParam = (MI_VPE_CallBackParam_t *)ptr;
    MI_VPE_InternalCallBackParam_t stInternalCBParam;

    memset(&stInternalCBParam, 0, sizeof(MI_VPE_InternalCallBackParam_t));
    /* a function of the kernel, not for programs */
    if (env && env->eFrom == E_MI_COMMON_CALL_FROM_IOCTL)
        return MI_ERR_VPE_NOT_SUPPORT;
    AUTO_LOCK(env, mutex);
    memcpy(&stInternalCBParam.stCallBackParam, pstCallBackParam, sizeof(MI_VPE_CallBackParam_t));
    s32Ret = MI_VPE_IMPL_CallBackTask_Unregister(&stInternalCBParam);

    return s32Ret;
}

MI_S32 MI_VPE_IOCTL_LoadPortZoomTable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_LoadZoomTable_t *pstLoadZoomtable = (MI_VPE_LoadZoomTable_t *)ptr;
    MI_VPE_CHANNEL u32ChnId = pstLoadZoomtable->VpeCh;
    MI_VPE_PORT u32PortId = pstLoadZoomtable->VpePort;
    MI_U32 u32EntryNum = pstLoadZoomtable->u32EntryNum;
    MI_VPE_ZoomEntry_t *pVirTableAddr = pstLoadZoomtable->pVirTableAddr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VPE_IMPL_LoadPortZoomTable(u32ChnId, u32PortId, pVirTableAddr, u32EntryNum);

    return s32Ret;
}

MI_S32 MI_VPE_IOCTL_StartPortZoom(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_StartZoomTable_t *pstStartPortZoom = (MI_VPE_StartZoomTable_t *)ptr;
    MI_VPE_CHANNEL u32ChnId = pstStartPortZoom->VpeCh;
    MI_VPE_PORT u32PortId = pstStartPortZoom->VpePort;
    MI_VPE_ZoomAttr_t *pstZoomAttr = &pstStartPortZoom->stZoomAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VPE_IMPL_StartPortZoom(u32ChnId, u32PortId, pstZoomAttr);

    return s32Ret;
}

MI_S32 MI_VPE_IOCTL_StopPortZoom(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_StopZoomTable_t *pstStopPortZoom = (MI_VPE_StopZoomTable_t *)ptr;
    MI_VPE_CHANNEL u32ChnId = pstStopPortZoom->VpeCh;
    MI_VPE_PORT u32PortId = pstStopPortZoom->VpePort;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VPE_IMPL_StopPortZoom(u32ChnId, u32PortId);

    return s32Ret;
}

MI_S32 MI_VPE_IOCTL_GetPortCurZoomAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_GetZoomAttr_t *pstGetZoomAttr = (MI_VPE_GetZoomAttr_t *)ptr;
    MI_VPE_CHANNEL u32ChnId = pstGetZoomAttr->VpeCh;
    MI_VPE_PORT u32PortId = pstGetZoomAttr->VpePort;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VPE_IMPL_GetPortCurZoomAttr(u32ChnId, u32PortId, &pstGetZoomAttr->stZoomAttr);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_EnableInputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_EnablePort_t *pstEnableInputPort = (MI_VPE_EnablePort_t *)ptr;
    MI_VPE_CHANNEL VpeCh = pstEnableInputPort->VpeCh;
    MI_VPE_PORT VpePort = pstEnableInputPort->VpePort;

    AUTO_LOCK(env, mutex);
    DBG_INFO(585, "<%s> Ch: %d Port: %d.\n", __func__, VpeCh, VpePort);
    s32Ret = MI_VPE_IMPL_EnableInputPort(VpeCh, VpePort);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_DisableInputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_DisablePort_t *pstDisableInputPort = (MI_VPE_DisablePort_t *)ptr;
    MI_VPE_CHANNEL VpeCh = pstDisableInputPort->VpeCh;
    MI_VPE_PORT VpePort = pstDisableInputPort->VpePort;

    AUTO_LOCK(env, mutex);
    DBG_INFO(598, "<%s> Ch: %d Port: %d.\n", __func__, VpeCh, VpePort);
    s32Ret = MI_VPE_IMPL_DisableInputPort(VpeCh, VpePort);

    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t ioctl_table[] = {
    MI_VPE_IOCTL_CreateChannel,
    MI_VPE_IOCTL_DestroyChannel,
    MI_VPE_IOCTL_GetChannelAttr,
    MI_VPE_IOCTL_SetChannelAttr,
    MI_VPE_IOCTL_StartChannel,
    MI_VPE_IOCTL_StopChannel,
    MI_VPE_IOCTL_SetChannelParam,
    MI_VPE_IOCTL_GetChannelParam,
    MI_VPE_IOCTL_SetChannelCrop,
    MI_VPE_IOCTL_GetChannelCrop,
    MI_VPE_IOCTL_GetChannelRegionLuma,
    MI_VPE_IOCTL_SetChannelRotation,
    MI_VPE_IOCTL_GetChannelRotation,
    MI_VPE_IOCTL_GetSubChnId,
    MI_VPE_IOCTL_EnablePort,
    MI_VPE_IOCTL_DisablePort,
    MI_VPE_IOCTL_SetPortMode,
    MI_VPE_IOCTL_GetPortMode,
    MI_VPE_IOCTL_SetPortCrop,
    MI_VPE_IOCTL_GetPortCrop,
    MI_VPE_IOCTL_SetPortPosition,
    MI_VPE_IOCTL_GetPortPosition,
    MI_VPE_IOCTL_SetIspApiData,
    MI_VPE_IOCTL_GetIspApiData,
    MI_VPE_IOCTL_SkipFrame,
    MI_VPE_IOCTL_Alloc_IspDataBuf,
    MI_VPE_IOCTL_Free_IspDataBuf,
    MI_VPE_IOCTL_LDCBegViewConfig,
    MI_VPE_IOCTL_LDCEndViewConfig,
    MI_VPE_IOCTL_LDCSetViewConfig,
    MI_VPE_IOCTL_CallBackTask_Register,
    MI_VPE_IOCTL_CallBackTask_Unregister,
    MI_VPE_IOCTL_LoadPortZoomTable,
    MI_VPE_IOCTL_StartPortZoom,
    MI_VPE_IOCTL_StopPortZoom,
    MI_VPE_IOCTL_GetPortCurZoomAttr,
    MI_VPE_IOCTL_EnableInputPort,
    MI_VPE_IOCTL_DisableInputPort,
    MI_VPE_IOCTL_LDCSetBatchViewConfig,
};

#define MI_VPE_IOCTL_NUM (sizeof(ioctl_table) / sizeof(ioctl_table[0]))

static ssize_t vpeproc_file_write(struct file *filp, const char *buf, size_t size, loff_t *off)
{
    char cmd[128];
    char param[4][128];
    char *k_buf = NULL;
    char *k_start = NULL;
    char *token = NULL;
    char delim[3] = " ";
    MI_U8 u8Len = 0;
    int i = 0;

    memset(param, 0, sizeof(param));
    k_buf = vmalloc(size);
    k_start = k_buf;
    if (copy_from_user(k_buf, buf, size))
    {
        MI_COMMON_Print("[%s] copy user data failed!!!\n", __FUNCTION__);
        goto EXIT;
    }

    for (i = 0; i < 5; i++)
    {
        token = strsep(&k_buf, delim);
        if (!token)
            break;
        u8Len = strlen(token);
        if (u8Len > 127)
        {
            MI_COMMON_Print("[%s] error: cmd %s, length %d > maxsize %d\n", __FUNCTION__, token, u8Len, 127);
            break;
        }
        if (i == 0)
            strcpy(cmd, token);
        else
            strcpy(param[i - 1], token);
    }

EXIT:
    vfree(k_start);
    mi_vpe_earlyInitDevParam(cmd, param);

    return size;
}

static ssize_t vpeproc_file_read(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    return 0;
}

static int vpeproc_file_open(struct inode *inode, struct file *fp)
{
    return 0;
}

static const struct file_operations vpeproc_fops = {
    .owner = THIS_MODULE,
    .write = vpeproc_file_write,
    .read = vpeproc_file_read,
    .open = vpeproc_file_open,
};

static void mi_vpe_insmod(const char *name)
{
    proc_create("vpe_debug", 0x644, proc_mkdir(name, NULL), &vpeproc_fops);
    MI_COMMON_Print("module [%s] init\n", name);
    MI_VPE_DevInitParam(0);
}

static void mi_vpe_process_init(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_VPE_IMPL_Init();
}

static void mi_vpe_process_exit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_VPE_IMPL_DeInit();
}

MI_MODULE_DECLARE(vpe, "20220607095135", ioctl_table, MI_VPE_IOCTL_NUM, mi_vpe_insmod, mi_vpe_process_init, mi_vpe_process_exit, NULL, NULL);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sigmastar");
