#define SIGMASTAR_MODULE_VERSION Sigmastar Module mi_vpe version: project_commit.aa6e4b0 sdk_commit.33b0b04 build_time.20201124143522
#define MI_MODULE_NAME "vpe"
#define MI_SYSCALL_IOCTL_FMT_INT

#include "mi_common_datatype.h"
#include "mi_syscall.h"
#include "mi_sys_datatype.h"
#include "mi_vpe_datatype.h"
#include "mi_isp_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "vpe_ioctl.h"

#ifdef CHIP_IFORD
/* The set for this chip is older and calls them with these arguments */
MI_S32 MI_ISP_EnableUserspace3A(MI_U32 Channel, MI_ISP_API_USERSPACE3A_ATTR_t *pAttr);
MI_S32 MI_ISP_DisableUserspace3A(MI_U32 Channel);
#else
MI_S32 MI_ISP_EnableUserspace3A(MI_U32 Dev, MI_U32 Channel);
MI_S32 MI_ISP_DisableUserspace3A(MI_U32 Dev, MI_U32 Channel);
#endif

MI_MODULE_DEFINE()

MI_S32 MI_VPE_CreateChannel(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelAttr_t *pstVpeChAttr)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_CreateChannel_t stCreateChannel;
#ifdef CHIP_IFORD
    MI_ISP_API_USERSPACE3A_ATTR_t stU3aAttr;
#endif

    memset(&stCreateChannel, 0, sizeof(stCreateChannel));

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

    stCreateChannel.stVpeChAttr.bEnLdc = pstVpeChAttr->bEnLdc;
    stCreateChannel.stVpeChAttr.u32ChnPortMode = pstVpeChAttr->u32ChnPortMode;

    stCreateChannel.stVpeChAttr.u32ChannelNum = 1;
    stCreateChannel.stVpeChAttr.u32SensorBindMask = pstVpeChAttr->eSensorBindId;
    stCreateChannel.stVpeChAttr.u32Sync3AType = 0;
    stCreateChannel.stVpeChAttr.bForceOutputBufBeforeLDC = FALSE;

    s32Ret = MI_SYSCALL(MI_VPE_CREATE_CHANNEL, &stCreateChannel);
#ifdef CHIP_IFORD
    stU3aAttr.ePixelFmt     = pstVpeChAttr->ePixFmt;
    stU3aAttr.eSensorBindId = pstVpeChAttr->eSensorBindId;
    MI_ISP_EnableUserspace3A(VpeCh, &stU3aAttr);
#else
    if (s32Ret == MI_SUCCESS)
    {
        MI_ISP_EnableUserspace3A(0, VpeCh);
    }
#endif

    return s32Ret;
}

MI_S32 MI_VPE_DestroyChannel(MI_VPE_CHANNEL VpeCh)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;

#ifdef CHIP_IFORD
    MI_ISP_DisableUserspace3A(VpeCh);
#else
    MI_ISP_DisableUserspace3A(0, VpeCh);
#endif

    s32Ret = MI_SYSCALL(MI_VPE_DESTROY_CHANNEL, &VpeCh);
    return s32Ret;
}
MI_S32 MI_VPE_GetChannelAttr(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelAttr_t *pstVpeChAttr)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_GetChannelAttr_t stGetChannelAttr;

    memset(&stGetChannelAttr, 0, sizeof(MI_VPE_GetChannelAttr_t));
    stGetChannelAttr.VpeCh = VpeCh;
    memcpy(&stGetChannelAttr.stVpeChAttr, pstVpeChAttr, sizeof(MI_VPE_ChannelAttr_t));
    s32Ret = MI_SYSCALL(MI_VPE_GET_CHANNEL_ATTR, &stGetChannelAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstVpeChAttr, &stGetChannelAttr.stVpeChAttr, sizeof(MI_VPE_ChannelAttr_t));
    }

    return s32Ret;
}

MI_S32 MI_VPE_SetChannelAttr(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelAttr_t *pstVpeChAttr)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_SetChannelAttr_t stSetChannelAttr;

    memset(&stSetChannelAttr, 0, sizeof(MI_VPE_SetChannelAttr_t));
    stSetChannelAttr.VpeCh = VpeCh;
    memcpy(&stSetChannelAttr.stVpeChAttr, pstVpeChAttr, sizeof(MI_VPE_ChannelAttr_t));
    s32Ret = MI_SYSCALL(MI_VPE_SET_CHANNEL_ATTR, &stSetChannelAttr);
    return s32Ret;
}

MI_S32 MI_VPE_StartChannel(MI_VPE_CHANNEL VpeCh)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    s32Ret = MI_SYSCALL(MI_VPE_START_CHANNEL, &VpeCh);
    return s32Ret;
}

MI_S32 MI_VPE_StopChannel(MI_VPE_CHANNEL VpeCh)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    s32Ret = MI_SYSCALL(MI_VPE_STOP_CHANNEL, &VpeCh);
    return s32Ret;
}

MI_S32 MI_VPE_SetChannelParam(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelPara_t *pstVpeParam)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_SetChannelParam_t stSetChannelParam;

    memset(&stSetChannelParam, 0, sizeof(MI_VPE_SetChannelParam_t));
    stSetChannelParam.VpeCh = VpeCh;
    memcpy(&stSetChannelParam.stVpeParam, pstVpeParam, sizeof(MI_VPE_ChannelPara_t));
    s32Ret = MI_SYSCALL(MI_VPE_SET_CHANNEL_PARAM, &stSetChannelParam);
    return s32Ret;
}

MI_S32 MI_VPE_GetChannelParam(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelPara_t *pstVpeParam)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_GetChannelParam_t stGetChannelParam;

    memset(&stGetChannelParam, 0, sizeof(MI_VPE_GetChannelParam_t));
    stGetChannelParam.VpeCh = VpeCh;
    memcpy(&stGetChannelParam.stVpeParam, pstVpeParam, sizeof(MI_VPE_ChannelPara_t));
    s32Ret = MI_SYSCALL(MI_VPE_GET_CHANNEL_PARAM, &stGetChannelParam);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstVpeParam, &stGetChannelParam.stVpeParam, sizeof(MI_VPE_ChannelPara_t));
    }

    return s32Ret;
}

MI_S32 MI_VPE_SetChannelCrop(MI_VPE_CHANNEL VpeCh, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_SetChannelCrop_t stSetChannelCrop;

    memset(&stSetChannelCrop, 0, sizeof(MI_VPE_SetChannelCrop_t));
    stSetChannelCrop.VpeCh = VpeCh;
    memcpy(&stSetChannelCrop.stCropInfo, pstCropInfo, sizeof(MI_SYS_WindowRect_t));
    s32Ret = MI_SYSCALL(MI_VPE_SET_CHANNEL_CROP, &stSetChannelCrop);
    return s32Ret;
}

MI_S32 MI_VPE_GetChannelCrop(MI_VPE_CHANNEL VpeCh, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_GetChannelCrop_t stGetChannelCrop;

    memset(&stGetChannelCrop, 0, sizeof(MI_VPE_GetChannelCrop_t));
    stGetChannelCrop.VpeCh = VpeCh;
    memcpy(&stGetChannelCrop.stCropInfo, pstCropInfo, sizeof(MI_SYS_WindowRect_t));
    s32Ret = MI_SYSCALL(MI_VPE_GET_CHANNEL_CROP, &stGetChannelCrop);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstCropInfo, &stGetChannelCrop.stCropInfo, sizeof(MI_SYS_WindowRect_t));
    }

    return s32Ret;
}

MI_S32 MI_VPE_GetChannelRegionLuma(MI_VPE_CHANNEL VpeCh, MI_VPE_RegionInfo_t *pstRegionInfo, MI_U32 *pu32LumaData, MI_S32 s32MilliSec)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_GetChannelRegionLuma_t stGetChannelRegionLuma;

#ifndef CHIP_IFORD
    if (pstRegionInfo->u32RegionNum > sizeof(stGetChannelRegionLuma.astWinRect) / sizeof(stGetChannelRegionLuma.astWinRect[0]))
    {
        return MI_ERR_VPE_ILLEGAL_PARAM;
    }
#endif

    memset(&stGetChannelRegionLuma, 0, sizeof(MI_VPE_GetChannelRegionLuma_t));
    stGetChannelRegionLuma.VpeCh = VpeCh;
    stGetChannelRegionLuma.s32MilliSec = s32MilliSec;
    stGetChannelRegionLuma.u32RegionNum = pstRegionInfo->u32RegionNum;
    memcpy(stGetChannelRegionLuma.astWinRect, pstRegionInfo->pstWinRect, sizeof(MI_SYS_WindowRect_t) * pstRegionInfo->u32RegionNum);
    s32Ret = MI_SYSCALL(MI_VPE_GET_CHANNEL_REGION_LUMA, &stGetChannelRegionLuma);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pu32LumaData, stGetChannelRegionLuma.au32LumaData, sizeof(MI_U32) * pstRegionInfo->u32RegionNum);
    }

    return s32Ret;
}

MI_S32 MI_VPE_SetChannelRotation(MI_VPE_CHANNEL VpeCh, MI_SYS_Rotate_e eType)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_SetChannelRotation_t stSetChannelRotation;

    memset(&stSetChannelRotation, 0, sizeof(MI_VPE_SetChannelRotation_t));
    stSetChannelRotation.VpeCh = VpeCh;
    stSetChannelRotation.eType = eType;
    s32Ret = MI_SYSCALL(MI_VPE_SET_CHANNEL_ROTATION, &stSetChannelRotation);
    return s32Ret;
}

MI_S32 MI_VPE_GetChannelRotation(MI_VPE_CHANNEL VpeCh, MI_SYS_Rotate_e *pType)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_GetChannelRotation_t stGetChannelRotation;

    memset(&stGetChannelRotation, 0, sizeof(MI_VPE_GetChannelRotation_t));
    stGetChannelRotation.VpeCh = VpeCh;
    s32Ret = MI_SYSCALL(MI_VPE_GET_CHANNEL_ROTATION, &stGetChannelRotation);
    if (s32Ret == MI_SUCCESS)
    {
        *pType = stGetChannelRotation.Type;
    }

    return s32Ret;
}

MI_S32 MI_VPE_EnablePort(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_EnablePort_t stEnablePort;

    memset(&stEnablePort, 0, sizeof(MI_VPE_EnablePort_t));
    stEnablePort.VpeCh = VpeCh;
    stEnablePort.VpePort = VpePort;
    s32Ret = MI_SYSCALL(MI_VPE_ENABLE_PORT, &stEnablePort);
    return s32Ret;
}

MI_S32 MI_VPE_DisablePort(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_DisablePort_t stDisablePort;

    memset(&stDisablePort, 0, sizeof(MI_VPE_DisablePort_t));
    stDisablePort.VpeCh = VpeCh;
    stDisablePort.VpePort = VpePort;
    s32Ret = MI_SYSCALL(MI_VPE_DISABLE_PORT, &stDisablePort);
    return s32Ret;
}

MI_S32 MI_VPE_SetPortMode(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_VPE_PortMode_t *pstVpeMode)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_SetPortMode_t stSetPortMode;

    memset(&stSetPortMode, 0, sizeof(MI_VPE_SetPortMode_t));
    stSetPortMode.VpeCh = VpeCh;
    stSetPortMode.VpePort = VpePort;
    memcpy(&stSetPortMode.stVpeMode, pstVpeMode, sizeof(MI_VPE_PortMode_t));
    s32Ret = MI_SYSCALL(MI_VPE_SET_PORT_MODE, &stSetPortMode);
    return s32Ret;
}

MI_S32 MI_VPE_GetPortMode(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_VPE_PortMode_t *pstVpeMode)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_GetPortMode_t stGetPortMode;

    memset(&stGetPortMode, 0, sizeof(MI_VPE_GetPortMode_t));
    stGetPortMode.VpeCh = VpeCh;
    stGetPortMode.VpePort = VpePort;
    s32Ret = MI_SYSCALL(MI_VPE_GET_PORT_MODE, &stGetPortMode);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstVpeMode, &stGetPortMode.stVpeMode, sizeof(MI_VPE_PortMode_t));
    }

    return s32Ret;
}

MI_S32 MI_VPE_SetPortCrop(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstOutCropInfo)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_SetPortCrop_t stSetPortCrop;

    memset(&stSetPortCrop, 0, sizeof(MI_VPE_SetPortCrop_t));
    stSetPortCrop.VpeCh = VpeCh;
    stSetPortCrop.VpePort = VpePort;
    memcpy(&stSetPortCrop.stOutCropInfo, pstOutCropInfo, sizeof(MI_SYS_WindowRect_t));
    s32Ret = MI_SYSCALL(MI_VPE_SET_PORT_CROP, &stSetPortCrop);
    return s32Ret;
}

MI_S32 MI_VPE_GetPortCrop(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstOutCropInfo)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_GetPortCrop_t stGetPortCrop;

    memset(&stGetPortCrop, 0, sizeof(MI_VPE_GetPortCrop_t));
    stGetPortCrop.VpeCh = VpeCh;
    stGetPortCrop.VpePort = VpePort;
    s32Ret = MI_SYSCALL(MI_VPE_GET_PORT_CROP, &stGetPortCrop);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstOutCropInfo, &stGetPortCrop.stOutCropInfo, sizeof(MI_SYS_WindowRect_t));
    }

    return s32Ret;
}

MI_S32 MI_VPE_SetPortShowPosition(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstPortPositionInfo)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_PortPosition_t stPortPositionInfo;

    memset(&stPortPositionInfo, 0, sizeof(MI_VPE_PortPosition_t));
    stPortPositionInfo.VpeCh = VpeCh;
    stPortPositionInfo.VpePort = VpePort;
    memcpy(&stPortPositionInfo.stPortPositionInfo, pstPortPositionInfo, sizeof(MI_SYS_WindowRect_t));
    s32Ret = MI_SYSCALL(MI_VPE_SET_PORT_POSITION, &stPortPositionInfo);
    return s32Ret;
}

MI_S32 MI_VPE_GetPortShowPosition(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstPortPositionInfo)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_PortPosition_t stPortPositionInfo;

    memset(&stPortPositionInfo, 0, sizeof(MI_VPE_PortPosition_t));
    stPortPositionInfo.VpeCh = VpeCh;
    stPortPositionInfo.VpePort = VpePort;
    s32Ret = MI_SYSCALL(MI_VPE_GET_PORT_POSITION, &stPortPositionInfo);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstPortPositionInfo, &stPortPositionInfo.stPortPositionInfo, sizeof(MI_SYS_WindowRect_t));
    }

    return s32Ret;
}

MI_S32 MI_VPE_SetIspApiData(MI_VPE_IspApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_IspApiData_t stSetIspApiData;

    memset(&stSetIspApiData, 0, sizeof(MI_VPE_IspApiData_t));
    stSetIspApiData.stIspApiDataHeader.u32Channel = pstIspDataHeader->u32Channel;
    stSetIspApiData.stIspApiDataHeader.u32CtrlID = pstIspDataHeader->u32CtrlID;
    stSetIspApiData.stIspApiDataHeader.u32DataLen = pstIspDataHeader->u32DataLen;
    stSetIspApiData.stIspApiDataHeader.u32HeadSize = pstIspDataHeader->u32HeadSize;
    stSetIspApiData.stIspApiDataHeader.s32Ret = pstIspDataHeader->s32Ret;
    stSetIspApiData.pVirData = pVirData;
    s32Ret = MI_SYSCALL(MI_VPE_SET_ISP_DATA, &stSetIspApiData);
    return s32Ret;
}

MI_S32 MI_VPE_GetIspApiData(MI_VPE_IspApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_IspApiData_t stGetIspApiData;

    memset(&stGetIspApiData, 0, sizeof(MI_VPE_IspApiData_t));
    stGetIspApiData.stIspApiDataHeader.u32Channel = pstIspDataHeader->u32Channel;
    stGetIspApiData.stIspApiDataHeader.u32CtrlID = pstIspDataHeader->u32CtrlID;
    stGetIspApiData.stIspApiDataHeader.u32DataLen = pstIspDataHeader->u32DataLen;
    stGetIspApiData.stIspApiDataHeader.u32HeadSize = pstIspDataHeader->u32HeadSize;
    stGetIspApiData.stIspApiDataHeader.s32Ret = pstIspDataHeader->s32Ret;
    stGetIspApiData.pVirData = pVirData;
    s32Ret = MI_SYSCALL(MI_VPE_GET_ISP_DATA, &stGetIspApiData);
    return s32Ret;
}

MI_S32 MI_VPE_SkipFrame(MI_VPE_CHANNEL VpeCh, MI_U32 u32FrameNum)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_SkipFrame_t stSkipFrame;

    memset(&stSkipFrame, 0, sizeof(MI_VPE_SkipFrame_t));
    stSkipFrame.VpeCh = VpeCh;
    stSkipFrame.u32SkipFrameNum = u32FrameNum;
    s32Ret = MI_SYSCALL(MI_VPE_SKIP_FRAME, &stSkipFrame);
    return s32Ret;
}

MI_S32 MI_VPE_Alloc_IspDataBuf(MI_U32 u32Size, void **pUserVirAddr)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_AllocIspData_t stIspData;

    memset(&stIspData, 0, sizeof(stIspData));
    stIspData.u32Size = u32Size;
    s32Ret = MI_SYSCALL(MI_VPE_ALLOC_ISP_BUF, &stIspData);
    *pUserVirAddr = stIspData.pUserVirAddr;

    return s32Ret;
}

MI_S32 MI_VPE_Free_IspDataBuf(void *pUserBuf)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_FreeIspData_t stVpeFreeIspApiData;

    memset(&stVpeFreeIspApiData, 0, sizeof(stVpeFreeIspApiData));
    stVpeFreeIspApiData.pUserVirAddr = pUserBuf;

    s32Ret = MI_SYSCALL(MI_VPE_FREE_ISP_BUF, &stVpeFreeIspApiData);

    return s32Ret;
}

MI_S32 MI_VPE_LDCSetViewConfig(MI_VPE_CHANNEL VpeCh, void *pConfigAddr, MI_U32 u32ConfigSize)
{
    void *pCfgBinBuff = NULL;
    MI_VPE_SetConfig_t stVpeSetViewCfg;
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;

    memset(&stVpeSetViewCfg, 0, sizeof(MI_VPE_SetConfig_t));

#ifdef CHIP_IFORD
    MI_VPE_Alloc_IspDataBuf(u32ConfigSize, &pCfgBinBuff);
#else
    s32Ret = MI_VPE_Alloc_IspDataBuf(u32ConfigSize, &pCfgBinBuff);
    if (s32Ret != MI_SUCCESS || pCfgBinBuff == NULL)
    {
        return s32Ret != MI_SUCCESS ? s32Ret : MI_ERR_VPE_NOMEM;
    }
#endif
    memcpy(pCfgBinBuff, pConfigAddr, u32ConfigSize);

    stVpeSetViewCfg.chnId = VpeCh;
    stVpeSetViewCfg.pConfAddr = pCfgBinBuff;
    stVpeSetViewCfg.u32Size = u32ConfigSize;

    s32Ret = MI_SYSCALL(MI_VPE_SETVIEWCFG, &stVpeSetViewCfg);

    MI_VPE_Free_IspDataBuf(pCfgBinBuff);

    return s32Ret;
}

MI_S32 MI_VPE_LDCBegViewConfig(MI_VPE_CHANNEL VpeCh)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    s32Ret = MI_SYSCALL(MI_VPE_BEG_SETVIEWCFG, &VpeCh);
    return s32Ret;
}

MI_S32 MI_VPE_LDCEndViewConfig(MI_VPE_CHANNEL VpeCh)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    s32Ret = MI_SYSCALL(MI_VPE_END_SETVIEWCFG, &VpeCh);
    return s32Ret;
}

MI_S32 MI_VPE_CreateMultiChannelStitch(MI_VPE_CHANNEL VpeCh, MI_VPE_MultiChannelStitchAttr_t *pstVpeChAttr)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_CreateChannel_t stCreateChannel;

    memset(&stCreateChannel, 0, sizeof(stCreateChannel));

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

    s32Ret = MI_SYSCALL(MI_VPE_CREATE_CHANNEL, &stCreateChannel);

    return s32Ret;
}

MI_S32 MI_VPE_InitDev(MI_VPE_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = _MI_WRAPPER_DEVICE_Open();
    if (s32Ret < 0)
    {
        return E_MI_ERR_FAILED;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VPE_DeInitDev(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL_CLOSE();

    return s32Ret;
}

MI_S32 MI_VPE_CallBackTask_Register(MI_VPE_CallBackParam_t *pstCallBackParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    return s32Ret;
}

MI_S32 MI_VPE_CallBackTask_Unregister(MI_VPE_CallBackParam_t *pstCallBackParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    return s32Ret;
}

MI_S32 MI_VPE_LoadPortZoomTable(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_VPE_ZoomTable_t *pZoomTable)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_LoadZoomTable_t stLoadZoomTable;

    memset(&stLoadZoomTable, 0, sizeof(MI_VPE_LoadZoomTable_t));
    stLoadZoomTable.VpeCh = VpeCh;
    stLoadZoomTable.VpePort = VpePort;
    stLoadZoomTable.u32EntryNum = pZoomTable->u32EntryNum;
    stLoadZoomTable.pVirTableAddr = pZoomTable->pVirTableAddr;
    s32Ret = MI_SYSCALL(MI_VPE_LOAD_PORT_ZOOMTABLE, &stLoadZoomTable);
    return s32Ret;
}

MI_S32 MI_VPE_StartPortZoom(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_VPE_ZoomAttr_t *pstZoomAttr)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_StartZoomTable_t stStartZoomTable;

    memset(&stStartZoomTable, 0, sizeof(MI_VPE_StartZoomTable_t));
    stStartZoomTable.VpeCh = VpeCh;
    stStartZoomTable.VpePort = VpePort;
    memcpy(&stStartZoomTable.stZoomAttr, pstZoomAttr, sizeof(MI_VPE_ZoomAttr_t));
    s32Ret = MI_SYSCALL(MI_VPE_START_PORT_ZOOM, &stStartZoomTable);
    return s32Ret;
}

MI_S32 MI_VPE_StopPortZoom(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_StopZoomTable_t stStopZoomTable;

    memset(&stStopZoomTable, 0, sizeof(MI_VPE_StopZoomTable_t));
    stStopZoomTable.VpeCh = VpeCh;
    stStopZoomTable.VpePort = VpePort;
    s32Ret = MI_SYSCALL(MI_VPE_STOP_PORT_ZOOM, &stStopZoomTable);
    return s32Ret;
}

MI_S32 MI_VPE_GetPortCurZoomAttr(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_VPE_ZoomAttr_t *pstZoomAttr)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_GetZoomAttr_t stGetPortZoomAttr;

    memset(&stGetPortZoomAttr, 0, sizeof(stGetPortZoomAttr));
    stGetPortZoomAttr.VpeCh = VpeCh;
    stGetPortZoomAttr.VpePort = VpePort;

    s32Ret = MI_SYSCALL(MI_VPE_GET_CUR_ZOOMATTR, &stGetPortZoomAttr);

    memcpy(pstZoomAttr, &stGetPortZoomAttr.stZoomAttr, sizeof(MI_VPE_ZoomAttr_t));

    return s32Ret;
}

MI_S32 MI_VPE_EnableInputPort(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_EnablePort_t stEnableInputPort;

    memset(&stEnableInputPort, 0, sizeof(MI_VPE_EnablePort_t));
    stEnableInputPort.VpeCh = VpeCh;
    stEnableInputPort.VpePort = VpePort;
    s32Ret = MI_SYSCALL(MI_VPE_ENABLE_INPUT_PORT, &stEnableInputPort);
    return s32Ret;
}

MI_S32 MI_VPE_DisableInputPort(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_DisablePort_t stDisableInputPort;

    memset(&stDisableInputPort, 0, sizeof(MI_VPE_DisablePort_t));
    stDisableInputPort.VpeCh = VpeCh;
    stDisableInputPort.VpePort = VpePort;
    s32Ret = MI_SYSCALL(MI_VPE_DISABLE_INPUT_PORT, &stDisableInputPort);
    return s32Ret;
}
