#include <linux/module.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_common_internal.h"
#include "mi_sys_datatype.h"
#include "mi_vpe_datatype.h"
#include "vpe_ioctl.h"

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction(int cmd);

#define MI_SYSCALL(request, arg)                    \
    ({                                              \
        MI_S32 _rval;                               \
        MI_DEVICE_Context_t _env;                   \
        MI_DEVICE_WrapperFunction_t _func;          \
        memset(&_env, 0, sizeof(_env));             \
        _func = MI_DEVICE_WrapperFunction(request); \
        _rval = _func(&_env, arg);                  \
        if (_env.pstMutex)                          \
            mutex_unlock(_env.pstMutex);            \
        _rval;                                      \
    })

MI_S32 MI_VPE_CreateChannel(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelAttr_t *pstVpeChAttr)
{
    MI_S32 s32Ret;
    MI_VPE_CreateChannel_t stCreateChannel;

    memset(&stCreateChannel, 0, sizeof(MI_VPE_CreateChannel_t));
    stCreateChannel.VpeCh = VpeCh;
    stCreateChannel.stVpeChAttr.u16MaxW = pstVpeChAttr->u16MaxW;
    stCreateChannel.stVpeChAttr.u16MaxH = pstVpeChAttr->u16MaxH;
    stCreateChannel.stVpeChAttr.ePixFmt = pstVpeChAttr->ePixFmt;
    stCreateChannel.stVpeChAttr.eHDRType = pstVpeChAttr->eHDRType;
    stCreateChannel.stVpeChAttr.bNrEn = pstVpeChAttr->bNrEn;
    stCreateChannel.stVpeChAttr.bEdgeEn = pstVpeChAttr->bEdgeEn;
    stCreateChannel.stVpeChAttr.bEsEn = pstVpeChAttr->bEsEn;
    stCreateChannel.stVpeChAttr.bContrastEn = pstVpeChAttr->bContrastEn;
    stCreateChannel.stVpeChAttr.bUvInvert = pstVpeChAttr->bUvInvert;
    stCreateChannel.stVpeChAttr.eRunningMode = pstVpeChAttr->eRunningMode;
    memcpy(&stCreateChannel.stVpeChAttr.tIspInitPara, &pstVpeChAttr->tIspInitPara, sizeof(MI_VPE_IspInitPara_t));
    memcpy(&stCreateChannel.stVpeChAttr.stLdcAttr, &pstVpeChAttr->stLdcAttr, sizeof(MI_VPE_LdcAttr_t));
    stCreateChannel.stVpeChAttr.bEnLdc = pstVpeChAttr->bEnLdc;
    stCreateChannel.stVpeChAttr.u32ChnPortMode = pstVpeChAttr->u32ChnPortMode;
    stCreateChannel.stVpeChAttr.u32ChannelNum = 1;
    stCreateChannel.stVpeChAttr.u32SensorBindMask = pstVpeChAttr->eSensorBindId;
    s32Ret = MI_SYSCALL(MI_VPE_CMD_CREATE_CHANNEL, &stCreateChannel);

    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_CreateChannel);

MI_S32 MI_VPE_DestroyChannel(MI_VPE_CHANNEL VpeCh)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(MI_VPE_CMD_DESTROY_CHANNEL, &VpeCh);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_DestroyChannel);

MI_S32 MI_VPE_GetChannelAttr(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelAttr_t *pstVpeChAttr)
{
    MI_S32 s32Ret;
    MI_VPE_GetChannelAttr_t stGetChannelAttr;

    stGetChannelAttr.VpeCh = VpeCh;
    memcpy(&stGetChannelAttr.stVpeChAttr, pstVpeChAttr, sizeof(MI_VPE_ChannelAttr_t));
    s32Ret = MI_SYSCALL(MI_VPE_CMD_GET_CHANNEL_ATTR, &stGetChannelAttr);
    if (s32Ret == MI_SUCCESS)
        memcpy(pstVpeChAttr, &stGetChannelAttr.stVpeChAttr, sizeof(MI_VPE_ChannelAttr_t));

    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_GetChannelAttr);

MI_S32 MI_VPE_SetChannelAttr(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelAttr_t *pstVpeChAttr)
{
    MI_S32 s32Ret;
    MI_VPE_SetChannelAttr_t stSetChannelAttr;

    stSetChannelAttr.VpeCh = VpeCh;
    memcpy(&stSetChannelAttr.stVpeChAttr, pstVpeChAttr, sizeof(MI_VPE_ChannelAttr_t));
    s32Ret = MI_SYSCALL(MI_VPE_CMD_SET_CHANNEL_ATTR, &stSetChannelAttr);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_SetChannelAttr);

MI_S32 MI_VPE_StartChannel(MI_VPE_CHANNEL VpeCh)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(MI_VPE_CMD_START_CHANNEL, &VpeCh);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_StartChannel);

MI_S32 MI_VPE_StopChannel(MI_VPE_CHANNEL VpeCh)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(MI_VPE_CMD_STOP_CHANNEL, &VpeCh);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_StopChannel);

MI_S32 MI_VPE_SetChannelParam(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelPara_t *pstVpeParam)
{
    MI_S32 s32Ret;
    MI_VPE_SetChannelParam_t stSetChannelParam;

    stSetChannelParam.VpeCh = VpeCh;
    memcpy(&stSetChannelParam.stVpeParam, pstVpeParam, sizeof(MI_VPE_ChannelPara_t));
    s32Ret = MI_SYSCALL(MI_VPE_CMD_SET_CHANNEL_PARAM, &stSetChannelParam);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_SetChannelParam);

MI_S32 MI_VPE_GetChannelParam(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelPara_t *pstVpeParam)
{
    MI_S32 s32Ret;
    MI_VPE_GetChannelParam_t stGetChannelParam;

    stGetChannelParam.VpeCh = VpeCh;
    memcpy(&stGetChannelParam.stVpeParam, pstVpeParam, sizeof(MI_VPE_ChannelPara_t));
    s32Ret = MI_SYSCALL(MI_VPE_CMD_GET_CHANNEL_PARAM, &stGetChannelParam);
    if (s32Ret == MI_SUCCESS)
        memcpy(pstVpeParam, &stGetChannelParam.stVpeParam, sizeof(MI_VPE_ChannelPara_t));

    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_GetChannelParam);

MI_S32 MI_VPE_SetChannelCrop(MI_VPE_CHANNEL VpeCh, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_S32 s32Ret;
    MI_VPE_SetChannelCrop_t stSetChannelCrop;

    stSetChannelCrop.VpeCh = VpeCh;
    memcpy(&stSetChannelCrop.stCropInfo, pstCropInfo, sizeof(MI_SYS_WindowRect_t));
    s32Ret = MI_SYSCALL(MI_VPE_CMD_SET_CHANNEL_CROP, &stSetChannelCrop);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_SetChannelCrop);

MI_S32 MI_VPE_GetChannelCrop(MI_VPE_CHANNEL VpeCh, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_S32 s32Ret;
    MI_VPE_GetChannelCrop_t stGetChannelCrop;

    stGetChannelCrop.VpeCh = VpeCh;
    memcpy(&stGetChannelCrop.stCropInfo, pstCropInfo, sizeof(MI_SYS_WindowRect_t));
    s32Ret = MI_SYSCALL(MI_VPE_CMD_GET_CHANNEL_CROP, &stGetChannelCrop);
    if (s32Ret == MI_SUCCESS)
        *pstCropInfo = stGetChannelCrop.stCropInfo;

    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_GetChannelCrop);

MI_S32 MI_VPE_GetChannelRegionLuma(MI_VPE_CHANNEL VpeCh, MI_VPE_RegionInfo_t *pstRegionInfo, MI_U32 *pu32LumaData, MI_S32 s32MilliSec)
{
    MI_S32 s32Ret;
    MI_VPE_GetChannelRegionLuma_t stGetChannelRegionLuma;

    memset(&stGetChannelRegionLuma, 0, sizeof(MI_VPE_GetChannelRegionLuma_t));
    stGetChannelRegionLuma.VpeCh = VpeCh;
    stGetChannelRegionLuma.s32MilliSec = s32MilliSec;
    stGetChannelRegionLuma.u32RegionNum = pstRegionInfo->u32RegionNum;
    memcpy(stGetChannelRegionLuma.astWinRect, pstRegionInfo->pstWinRect, sizeof(MI_SYS_WindowRect_t) * pstRegionInfo->u32RegionNum);
    s32Ret = MI_SYSCALL(MI_VPE_CMD_GET_CHANNEL_REGION_LUMA, &stGetChannelRegionLuma);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pu32LumaData, stGetChannelRegionLuma.au32LumaData, sizeof(MI_U32) * pstRegionInfo->u32RegionNum);
    }

    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_GetChannelRegionLuma);

MI_S32 MI_VPE_SetChannelRotation(MI_VPE_CHANNEL VpeCh, MI_SYS_Rotate_e eType)
{
    MI_S32 s32Ret;
    MI_VPE_SetChannelRotation_t stSetChannelRotation;

    stSetChannelRotation.VpeCh = VpeCh;
    stSetChannelRotation.eType = eType;
    s32Ret = MI_SYSCALL(MI_VPE_CMD_SET_CHANNEL_ROTATION, &stSetChannelRotation);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_SetChannelRotation);

MI_S32 MI_VPE_GetChannelRotation(MI_VPE_CHANNEL VpeCh, MI_SYS_Rotate_e *pType)
{
    MI_S32 s32Ret;
    MI_VPE_GetChannelRotation_t stGetChannelRotation;

    memset(&stGetChannelRotation, 0, sizeof(MI_VPE_GetChannelRotation_t));
    stGetChannelRotation.VpeCh = VpeCh;
    s32Ret = MI_SYSCALL(MI_VPE_CMD_GET_CHANNEL_ROTATION, &stGetChannelRotation);
    if (s32Ret == MI_SUCCESS)
        *pType = stGetChannelRotation.Type;

    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_GetChannelRotation);

MI_S32 MI_VPE_EnablePort(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort)
{
    MI_S32 s32Ret;
    MI_VPE_EnablePort_t stEnablePort;

    stEnablePort.VpeCh = VpeCh;
    stEnablePort.VpePort = VpePort;
    s32Ret = MI_SYSCALL(MI_VPE_CMD_ENABLE_PORT, &stEnablePort);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_EnablePort);

MI_S32 MI_VPE_DisablePort(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort)
{
    MI_S32 s32Ret;
    MI_VPE_DisablePort_t stDisablePort;

    stDisablePort.VpeCh = VpeCh;
    stDisablePort.VpePort = VpePort;
    s32Ret = MI_SYSCALL(MI_VPE_CMD_DISABLE_PORT, &stDisablePort);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_DisablePort);

MI_S32 MI_VPE_SetPortMode(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_VPE_PortMode_t *pstVpeMode)
{
    MI_S32 s32Ret;
    MI_VPE_SetPortMode_t stSetPortMode;

    stSetPortMode.VpeCh = VpeCh;
    stSetPortMode.VpePort = VpePort;
    memcpy(&stSetPortMode.stVpeMode, pstVpeMode, sizeof(MI_VPE_PortMode_t));
    s32Ret = MI_SYSCALL(MI_VPE_CMD_SET_PORT_MODE, &stSetPortMode);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_SetPortMode);

MI_S32 MI_VPE_GetPortMode(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_VPE_PortMode_t *pstVpeMode)
{
    MI_S32 s32Ret;
    MI_VPE_GetPortMode_t stGetPortMode;

    memset(&stGetPortMode, 0, sizeof(MI_VPE_GetPortMode_t));
    stGetPortMode.VpeCh = VpeCh;
    stGetPortMode.VpePort = VpePort;
    s32Ret = MI_SYSCALL(MI_VPE_CMD_GET_PORT_MODE, &stGetPortMode);
    if (s32Ret == MI_SUCCESS)
        memcpy(pstVpeMode, &stGetPortMode.stVpeMode, sizeof(MI_VPE_PortMode_t));

    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_GetPortMode);

MI_S32 MI_VPE_SetPortCrop(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstOutCropInfo)
{
    MI_S32 s32Ret;
    MI_VPE_SetPortCrop_t stSetPortCrop;

    stSetPortCrop.VpeCh = VpeCh;
    stSetPortCrop.VpePort = VpePort;
    memcpy(&stSetPortCrop.stOutCropInfo, pstOutCropInfo, sizeof(MI_SYS_WindowRect_t));
    s32Ret = MI_SYSCALL(MI_VPE_CMD_SET_PORT_CROP, &stSetPortCrop);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_SetPortCrop);

MI_S32 MI_VPE_GetPortCrop(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstOutCropInfo)
{
    MI_S32 s32Ret;
    MI_VPE_GetPortCrop_t stGetPortCrop;

    memset(&stGetPortCrop, 0, sizeof(MI_VPE_GetPortCrop_t));
    stGetPortCrop.VpeCh = VpeCh;
    stGetPortCrop.VpePort = VpePort;
    s32Ret = MI_SYSCALL(MI_VPE_CMD_GET_PORT_CROP, &stGetPortCrop);
    if (s32Ret == MI_SUCCESS)
        *pstOutCropInfo = stGetPortCrop.stOutCropInfo;

    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_GetPortCrop);

MI_S32 MI_VPE_SetPortShowPosition(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstPortPositionInfo)
{
    MI_S32 s32Ret;
    MI_VPE_PortPosition_t stPortPositionInfo;

    stPortPositionInfo.VpeCh = VpeCh;
    stPortPositionInfo.VpePort = VpePort;
    memcpy(&stPortPositionInfo.stPortPositionInfo, pstPortPositionInfo, sizeof(MI_SYS_WindowRect_t));
    s32Ret = MI_SYSCALL(MI_VPE_CMD_SET_PORT_SHOW_POSITION, &stPortPositionInfo);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_SetPortShowPosition);

MI_S32 MI_VPE_GetPortShowPosition(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstPortPositionInfo)
{
    MI_S32 s32Ret;
    MI_VPE_PortPosition_t stPortPositionInfo;

    memset(&stPortPositionInfo, 0, sizeof(MI_VPE_PortPosition_t));
    stPortPositionInfo.VpeCh = VpeCh;
    stPortPositionInfo.VpePort = VpePort;
    s32Ret = MI_SYSCALL(MI_VPE_CMD_GET_PORT_SHOW_POSITION, &stPortPositionInfo);
    if (s32Ret == MI_SUCCESS)
        *pstPortPositionInfo = stPortPositionInfo.stPortPositionInfo;

    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_GetPortShowPosition);

MI_S32 MI_VPE_SetIspApiData(MI_VPE_IspApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32 s32Ret;
    MI_VPE_IspApiData_t stSetIspApiData;

    stSetIspApiData.stIspApiDataHeader.u32Channel = pstIspDataHeader->u32Channel;
    stSetIspApiData.stIspApiDataHeader.u32CtrlID = pstIspDataHeader->u32CtrlID;
    stSetIspApiData.stIspApiDataHeader.u32DataLen = pstIspDataHeader->u32DataLen;
    stSetIspApiData.stIspApiDataHeader.u32HeadSize = pstIspDataHeader->u32HeadSize;
    stSetIspApiData.stIspApiDataHeader.s32Ret = pstIspDataHeader->s32Ret;
    stSetIspApiData.pVirData = pVirData;
    s32Ret = MI_SYSCALL(MI_VPE_CMD_SET_ISP_API_DATA, &stSetIspApiData);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_SetIspApiData);

MI_S32 MI_VPE_GetIspApiData(MI_VPE_IspApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32 s32Ret;
    MI_VPE_IspApiData_t stGetIspApiData;

    stGetIspApiData.stIspApiDataHeader.u32Channel = pstIspDataHeader->u32Channel;
    stGetIspApiData.stIspApiDataHeader.u32CtrlID = pstIspDataHeader->u32CtrlID;
    stGetIspApiData.stIspApiDataHeader.u32DataLen = pstIspDataHeader->u32DataLen;
    stGetIspApiData.stIspApiDataHeader.u32HeadSize = pstIspDataHeader->u32HeadSize;
    stGetIspApiData.stIspApiDataHeader.s32Ret = pstIspDataHeader->s32Ret;
    stGetIspApiData.pVirData = pVirData;
    s32Ret = MI_SYSCALL(MI_VPE_CMD_GET_ISP_API_DATA, &stGetIspApiData);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_GetIspApiData);

MI_S32 MI_VPE_SkipFrame(MI_VPE_CHANNEL VpeCh, MI_U32 u32FrameNum)
{
    MI_S32 s32Ret;
    MI_VPE_SkipFrame_t stSkipFrame;

    stSkipFrame.VpeCh = VpeCh;
    stSkipFrame.u32SkipFrameNum = u32FrameNum;
    s32Ret = MI_SYSCALL(MI_VPE_CMD_SKIP_FRAME, &stSkipFrame);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_SkipFrame);

MI_S32 MI_VPE_Alloc_IspDataBuf(MI_U32 u32Size, void **pUserVirAddr)
{
    MI_S32 s32Ret;
    MI_VPE_AllocIspData_t stIspData;

    memset(&stIspData, 0, sizeof(MI_VPE_AllocIspData_t));
    stIspData.u32Size = u32Size;
    s32Ret = MI_SYSCALL(MI_VPE_CMD_ALLOC_ISP_DATA_BUF, &stIspData);
    *pUserVirAddr = stIspData.pUserVirAddr;

    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_Alloc_IspDataBuf);

MI_S32 MI_VPE_Free_IspDataBuf(void *pUserBuf)
{
    MI_S32 s32Ret;
    MI_VPE_FreeIspData_t stVpeFreeIspApiData;

    stVpeFreeIspApiData.pUserVirAddr = pUserBuf;
    s32Ret = MI_SYSCALL(MI_VPE_CMD_FREE_ISP_DATA_BUF, &stVpeFreeIspApiData);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_Free_IspDataBuf);

MI_S32 MI_VPE_LDCSetViewConfig(MI_VPE_CHANNEL VpeCh, void *pConfigAddr, MI_U32 u32ConfigSize)
{
    MI_S32 s32Ret;
    MI_VPE_SetConfig_t stVpeSetViewCfg;

    stVpeSetViewCfg.chnId = VpeCh;
    stVpeSetViewCfg.pConfAddr = pConfigAddr;
    stVpeSetViewCfg.u32Size = u32ConfigSize;
    s32Ret = MI_SYSCALL(MI_VPE_CMD_LDC_SET_VIEW_CONFIG, &stVpeSetViewCfg);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_LDCSetViewConfig);

MI_S32 MI_VPE_LDCSetBatchViewConfig(MI_VPE_CHANNEL VpeCh, MI_VPE_LdcConfig_t *pstViewCfg, MI_U32 u32CfgNum)
{
    MI_S32 s32Ret;
    MI_VPE_SetBatchViewConfig_t stVpeSetViewCfg;

    stVpeSetViewCfg.chnId = VpeCh;
    stVpeSetViewCfg.pstViewCfg = pstViewCfg;
    stVpeSetViewCfg.u32CfgNum = u32CfgNum;
    s32Ret = MI_SYSCALL(MI_VPE_CMD_LDC_SET_BATCH_VIEW_CONFIG, &stVpeSetViewCfg);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_LDCSetBatchViewConfig);

MI_S32 MI_VPE_LDCBegViewConfig(MI_VPE_CHANNEL VpeCh)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(MI_VPE_CMD_LDC_BEG_VIEW_CONFIG, &VpeCh);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_LDCBegViewConfig);

MI_S32 MI_VPE_LDCEndViewConfig(MI_VPE_CHANNEL VpeCh)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(MI_VPE_CMD_LDC_END_VIEW_CONFIG, &VpeCh);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_LDCEndViewConfig);

MI_S32 MI_VPE_GetSubChnId(MI_VPE_CHANNEL VpeMainChn, MI_VPE_SensorChannel_e eSensorBindId, MI_VPE_CHANNEL *pVpeSubChn)
{
    MI_S32 s32Ret;
    MI_VPE_GetSubChnId_t stGetSubChnId;

    stGetSubChnId.VpeMainChn = VpeMainChn;
    stGetSubChnId.eSensorBindId = eSensorBindId;
    stGetSubChnId.VpeSubChn = 0;
    s32Ret = MI_SYSCALL(MI_VPE_CMD_GET_SUB_CHNID, &stGetSubChnId);
    if (s32Ret == MI_SUCCESS)
        *pVpeSubChn = stGetSubChnId.VpeSubChn;

    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_GetSubChnId);

MI_S32 MI_VPE_CreateMultiChannelStitch(MI_VPE_CHANNEL VpeCh, MI_VPE_MultiChannelStitchAttr_t *pstVpeChAttr)
{
    MI_S32 s32Ret;
    MI_VPE_CreateChannel_t stCreateChannel;

    memset(&stCreateChannel, 0, sizeof(MI_VPE_CreateChannel_t));
    stCreateChannel.VpeCh = VpeCh;
    stCreateChannel.stVpeChAttr.u16MaxW = pstVpeChAttr->u16MaxW;
    stCreateChannel.stVpeChAttr.u16MaxH = pstVpeChAttr->u16MaxH;
    stCreateChannel.stVpeChAttr.ePixFmt = pstVpeChAttr->ePixFmt;
    stCreateChannel.stVpeChAttr.eHDRType = pstVpeChAttr->eHDRType;
    stCreateChannel.stVpeChAttr.u32ChnPortMode = pstVpeChAttr->u32ChnPortMode;
    stCreateChannel.stVpeChAttr.eRunningMode = pstVpeChAttr->eRunningMode;
    stCreateChannel.stVpeChAttr.bEnLdc = pstVpeChAttr->bEnLdc;
    memcpy(&stCreateChannel.stVpeChAttr.tIspInitPara, &pstVpeChAttr->tIspInitPara, sizeof(MI_VPE_IspInitPara_t));
    stCreateChannel.stVpeChAttr.u32SensorBindMask = pstVpeChAttr->u32StitchedSensorBitmap;
    stCreateChannel.stVpeChAttr.u32ChannelNum = pstVpeChAttr->u32MultiChannelNum;
    stCreateChannel.stVpeChAttr.u32Sync3AType = pstVpeChAttr->u32Sync3AType;
    stCreateChannel.stVpeChAttr.bForceOutputBufBeforeLDC = pstVpeChAttr->bForceOutputBufBeforeLDC;
    s32Ret = MI_SYSCALL(MI_VPE_CMD_CREATE_MULTI_CHANNEL_STITCH, &stCreateChannel);

    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_CreateMultiChannelStitch);

MI_S32 MI_VPE_InitDev(MI_VPE_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    return s32Ret;
}

MI_S32 MI_VPE_DeInitDev(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    return s32Ret;
}

MI_S32 MI_VPE_CallBackTask_Register(MI_VPE_CallBackParam_t *pstCallBackParam)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(MI_VPE_CMD_CALL_BACK_TASK_REGISTER, pstCallBackParam);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_CallBackTask_Register);

MI_S32 MI_VPE_CallBackTask_Unregister(MI_VPE_CallBackParam_t *pstCallBackParam)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(MI_VPE_CMD_CALL_BACK_TASK_UNREGISTER, pstCallBackParam);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_CallBackTask_Unregister);

MI_S32 MI_VPE_LoadPortZoomTable(MI_VPE_CHANNEL VpeCh, MI_VPE_OutputPortId_e VpePortMask, MI_VPE_ZoomTable_t *pZoomTable)
{
    MI_S32 s32Ret;
    MI_VPE_LoadZoomTable_t stLoadZoomTable;

    stLoadZoomTable.VpeCh = VpeCh;
    stLoadZoomTable.VpePort = VpePortMask;
    stLoadZoomTable.u32EntryNum = pZoomTable->u32EntryNum;
    stLoadZoomTable.pVirTableAddr = pZoomTable->pVirTableAddr;
    s32Ret = MI_SYSCALL(MI_VPE_CMD_LOAD_PORT_ZOOM_TABLE, &stLoadZoomTable);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_LoadPortZoomTable);

MI_S32 MI_VPE_StartPortZoom(MI_VPE_CHANNEL VpeCh, MI_VPE_OutputPortId_e VpePortMask, MI_VPE_ZoomAttr_t *pstZoomAttr)
{
    MI_S32 s32Ret;
    MI_VPE_StartZoomTable_t stStartZoomTable;

    stStartZoomTable.VpeCh = VpeCh;
    stStartZoomTable.VpePort = VpePortMask;
    memcpy(&stStartZoomTable.stZoomAttr, pstZoomAttr, sizeof(MI_VPE_ZoomAttr_t));
    s32Ret = MI_SYSCALL(MI_VPE_CMD_START_PORT_ZOOM, &stStartZoomTable);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_StartPortZoom);

MI_S32 MI_VPE_StopPortZoom(MI_VPE_CHANNEL VpeCh, MI_VPE_OutputPortId_e VpePortMask)
{
    MI_S32 s32Ret;
    MI_VPE_StopZoomTable_t stStopZoomTable;

    stStopZoomTable.VpeCh = VpeCh;
    stStopZoomTable.VpePort = VpePortMask;
    s32Ret = MI_SYSCALL(MI_VPE_CMD_STOP_PORT_ZOOM, &stStopZoomTable);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_StopPortZoom);

MI_S32 MI_VPE_GetPortCurZoomAttr(MI_VPE_CHANNEL VpeCh, MI_VPE_OutputPortId_e VpePort, MI_VPE_ZoomAttr_t *pstZoomAttr)
{
    MI_S32 s32Ret;
    MI_VPE_GetZoomAttr_t stGetPortZoomAttr;

    memset(&stGetPortZoomAttr, 0, sizeof(MI_VPE_GetZoomAttr_t));
    stGetPortZoomAttr.VpeCh = VpeCh;
    stGetPortZoomAttr.VpePort = VpePort;
    s32Ret = MI_SYSCALL(MI_VPE_CMD_GET_PORT_CUR_ZOOM_ATTR, &stGetPortZoomAttr);
    memcpy(pstZoomAttr, &stGetPortZoomAttr.stZoomAttr, sizeof(MI_VPE_ZoomAttr_t));

    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_GetPortCurZoomAttr);

MI_S32 MI_VPE_EnableInputPort(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort)
{
    MI_S32 s32Ret;
    MI_VPE_EnablePort_t stEnableInputPort;

    stEnableInputPort.VpeCh = VpeCh;
    stEnableInputPort.VpePort = VpePort;
    s32Ret = MI_SYSCALL(MI_VPE_CMD_ENABLE_INPUT_PORT, &stEnableInputPort);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_EnableInputPort);

MI_S32 MI_VPE_DisableInputPort(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort)
{
    MI_S32 s32Ret;
    MI_VPE_DisablePort_t stDisableInputPort;

    stDisableInputPort.VpeCh = VpeCh;
    stDisableInputPort.VpePort = VpePort;
    s32Ret = MI_SYSCALL(MI_VPE_CMD_DISABLE_INPUT_PORT, &stDisableInputPort);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VPE_DisableInputPort);
