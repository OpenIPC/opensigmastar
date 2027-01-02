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
    MI_VPE_ChannelAttr_t *pstVpeChAttr = &pstCreateChannel->stVpeChAttr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(65, "<%s> Ch: %d.\n", __func__, VpeCh);
    s32Ret = MI_VPE_IMPL_CreateChannel(VpeCh, pstVpeChAttr);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_DestroyChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_CHANNEL VpeCh = *(MI_VPE_CHANNEL *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(76, "<%s> Ch: %d.\n", __func__, VpeCh);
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
    DBG_INFO(89, "<%s> Ch: %d.\n", __func__, VpeCh);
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
    DBG_INFO(103, "<%s> Ch: %d.\n", __func__, VpeCh);
    s32Ret = MI_VPE_IMPL_SetChannelAttr(VpeCh, pstVpeChAttr);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_StartChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_CHANNEL VpeCh = *(MI_VPE_CHANNEL *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(114, "<%s> Ch: %d.\n", __func__, VpeCh);
    s32Ret = MI_VPE_IMPL_StartChannel(VpeCh);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_StopChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_CHANNEL VpeCh = *(MI_VPE_CHANNEL *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(125, "<%s> Ch: %d.\n", __func__, VpeCh);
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
    DBG_INFO(139, "<%s> Ch: %d.\n", __func__, VpeCh);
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
    DBG_INFO(153, "<%s> Ch: %d.\n", __func__, VpeCh);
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
    DBG_INFO(167, "<%s> Ch: %d.\n", __func__, VpeCh);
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
    DBG_INFO(181, "<%s> Ch: %d.\n", __func__, VpeCh);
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

    memset(&stRegionInfo, 0, sizeof(MI_VPE_RegionInfo_t));
    stRegionInfo.pstWinRect = pstGetChannelRegionLuma->astWinRect;
    stRegionInfo.u32RegionNum = pstGetChannelRegionLuma->u32RegionNum;
    AUTO_LOCK(env, mutex);
    DBG_INFO(199, "<%s> Ch: %d.\n", __func__, VpeCh);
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
    DBG_INFO(213, "<%s> Ch: %d eType: %d.\n", __func__, VpeCh, eType);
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
    DBG_INFO(227, "<%s> Ch: %d.\n", __func__, VpeCh);
    s32Ret = MI_VPE_IMPL_GetChannelRotation(VpeCh, pType);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_EnablePort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_EnablePort_t *pstEnablePort = (MI_VPE_EnablePort_t *)ptr;
    MI_VPE_CHANNEL VpeCh = pstEnablePort->VpeCh;
    MI_VPE_PORT VpePort = pstEnablePort->VpePort;

    AUTO_LOCK(env, mutex);
    DBG_INFO(240, "<%s> Ch: %d Port: %d.\n", __func__, VpeCh, VpePort);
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
    DBG_INFO(254, "<%s> Ch: %d Port: %d.\n", __func__, VpeCh, VpePort);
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
    DBG_INFO(268, "<%s> Ch: %d Port: %d.\n", __func__, VpeCh, VpePort);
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
    DBG_INFO(283, "<%s> Ch: %d Port: %d.\n", __func__, VpeCh, VpePort);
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
    DBG_INFO(323, "<%s> Ch: %d Port: %d.\n", __func__, VpeCh, VpePort);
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
    DBG_INFO(338, "<%s> Ch: %d Port: %d.\n", __func__, VpeCh, VpePort);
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
    DBG_INFO(353, "<%s> Ch: %d Port: %d.\n", __func__, VpeCh, VpePort);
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
    DBG_INFO(368, "<%s> Ch: %d Port: %d.\n", __func__, VpeCh, VpePort);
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
    DBG_INFO(382, "<%s> Ch: %d.\n", __func__, VpeCh);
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
    DBG_INFO(410, "<%s>\n", __func__);
    s32Ret = MI_VPE_IMPL_Free_IspDataBuf(pstVpeIspFreeData->pUserVirAddr);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_LDCBegViewConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_CHANNEL VpeCh = *(MI_VPE_CHANNEL *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(422, "<%s> Ch: %d.\n", __func__, VpeCh);
    s32Ret = MI_VPE_IMPL_LDCBegViewConfig(VpeCh);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_LDCEndViewConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_CHANNEL VpeCh = *(MI_VPE_CHANNEL *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(433, "<%s> Ch: %d.\n", __func__, VpeCh);
    s32Ret = MI_VPE_IMPL_LDCEndViewConfig(VpeCh);

    return s32Ret;
}

static MI_S32 MI_VPE_IOCTL_LDCSetViewConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_SetConfig_t *pstSetViewCfg = (MI_VPE_SetConfig_t *)ptr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(445, "<%s> Ch: %d.\n", __func__, pstSetViewCfg->chnId);
    s32Ret = MI_VPE_IMPL_LDCSetViewConfig(pstSetViewCfg->chnId, pstSetViewCfg->pConfAddr, pstSetViewCfg->u32Size);

    return s32Ret;
}

MI_S32 MI_VPE_IOCTL_CallBackTask_Register(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VPE_CallBackParam_t *pstCallBackParam = (MI_VPE_CallBackParam_t *)ptr;
    MI_VPE_InternalCallBackParam_t stInternalCBParam;

    memset(&stInternalCBParam, 0, sizeof(MI_VPE_InternalCallBackParam_t));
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
    AUTO_LOCK(env, mutex);
    memcpy(&stInternalCBParam.stCallBackParam, pstCallBackParam, sizeof(MI_VPE_CallBackParam_t));
    s32Ret = MI_VPE_IMPL_CallBackTask_Unregister(&stInternalCBParam);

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
};

#define MI_VPE_IOCTL_NUM (sizeof(ioctl_table) / sizeof(ioctl_table[0]))

static ssize_t vpeproc_file_write(struct file *filp, const char *buf, size_t size, loff_t *off)
{
    char cmd[32] = "";
    char *k_buf;
    char param[4][128];

    memset(param, 0, sizeof(param));
    if (size > PAGE_SIZE)
        return -EINVAL;
    k_buf = vzalloc(size + 1);
    if (!k_buf)
        return -ENOMEM;
    if (copy_from_user(k_buf, buf, size))
    {
        MI_COMMON_Print("[%s] copy user data failed!!!\n", __FUNCTION__);
        vfree(k_buf);
        return -EFAULT;
    }

    sscanf(k_buf, "%31s %127s %127s %127s %127s", cmd, param[0], param[1], param[2], param[3]);
    vfree(k_buf);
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
    struct proc_dir_entry *vpeproc_dir;

    vpeproc_dir = proc_mkdir(name, NULL);
    proc_create("vpe_debug", 0x644, vpeproc_dir, &vpeproc_fops);
    MI_COMMON_Print("module [%s] init\n", name);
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

MI_MODULE_DECLARE(vpe, "20201022145956", ioctl_table, MI_VPE_IOCTL_NUM, mi_vpe_insmod, mi_vpe_process_init, mi_vpe_process_exit, NULL, NULL);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sigmastar");
