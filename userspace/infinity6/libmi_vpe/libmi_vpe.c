/*
 * libmi_vpe.so for SigmaStar infinity6 (SSC323, SSC325), rebuilt from SigmaStar's
 * library, with the same exports.
 */
#include "libmi_vpe.h"
#include "mi_ioctl.h"

HIDDEN int midev_fd = -1;
HIDDEN char g_12050[] = "Sigmastar Module version: project_commit.7b7bb9706 sdk_commit.7b7bb9706/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531 build_time.20200730093947";
HIDDEN char *g_12118;

HIDDEN extern char g_12050[];
HIDDEN extern char *g_12118;

int _MI_WRAPPER_DEVICE_Open(void)
{
	g_12118 = g_12050;
	if (midev_fd == -1) {
		midev_fd = open("/dev/mi_vpe", O_RDWR);
	}
	if (midev_fd < 0)
		printf("[%s] failed to open %s!(%s)\n", "vpe", "/dev/mi/vpe", strerror(errno));
	return midev_fd;
}

MI_S32 MI_VPE_CreateChannel(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelAttr_t *pstVpeChAttr)
{
	MI_S32 s32Ret = 0xa0078012;
	MI_VPE_CreateChannel_t stCreateChannel;

	memset(&stCreateChannel, 0, sizeof(stCreateChannel));
	memcpy(&stCreateChannel.stVpeChAttr, pstVpeChAttr, sizeof(MI_VPE_ChannelAttr_t));
	stCreateChannel.VpeCh = VpeCh;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40206900, sizeof(stCreateChannel), &stCreateChannel, "vpe");
	return s32Ret;
}

MI_S32 MI_VPE_DestroyChannel(MI_VPE_CHANNEL VpeCh)
{
	MI_S32 s32Ret = 0xa0078012;

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046901, sizeof(VpeCh), &VpeCh, "vpe");
	return s32Ret;
}

MI_S32 MI_VPE_GetChannelAttr(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelAttr_t *pstVpeChAttr)
{
	MI_S32 s32Ret = 0xa0078012;
	MI_VPE_GetChannelAttr_t stGetChannelAttr;

	memset(&stGetChannelAttr, 0, sizeof(stGetChannelAttr));
	stGetChannelAttr.VpeCh = VpeCh;
	memcpy(&stGetChannelAttr.stVpeChAttr, pstVpeChAttr, sizeof(stGetChannelAttr.stVpeChAttr));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0206902, sizeof(stGetChannelAttr),
			  &stGetChannelAttr, "vpe");
	if (s32Ret == 0)
		memcpy(pstVpeChAttr, &stGetChannelAttr.stVpeChAttr, sizeof(stGetChannelAttr.stVpeChAttr));
	return s32Ret;
}

MI_S32 MI_VPE_SetChannelAttr(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelAttr_t *pstVpeChAttr)
{
	MI_S32 s32Ret = 0xa0078012;
	MI_VPE_SetChannelAttr_t stSetChannelAttr;

	memset(&stSetChannelAttr, 0, sizeof(stSetChannelAttr));
	stSetChannelAttr.VpeCh = VpeCh;
	memcpy(&stSetChannelAttr.stVpeChAttr, pstVpeChAttr, sizeof(MI_VPE_ChannelAttr_t));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40206903, sizeof(stSetChannelAttr), &stSetChannelAttr, "vpe");
	return s32Ret;
}

MI_S32 MI_VPE_StartChannel(MI_VPE_CHANNEL VpeCh)
{
	MI_S32 s32Ret = 0xa0078012;

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046904, sizeof(VpeCh), &VpeCh, "vpe");
	return s32Ret;
}

MI_S32 MI_VPE_StopChannel(MI_VPE_CHANNEL VpeCh)
{
	MI_S32 s32Ret = 0xa0078012;

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046905, sizeof(VpeCh), &VpeCh, "vpe");
	return s32Ret;
}

MI_S32 MI_VPE_SetChannelParam(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelPara_t *pstVpeParam)
{
	MI_S32 s32Ret = 0xa0078012;
	MI_VPE_SetChannelParam_t stSetChannelParam;

	memset(&stSetChannelParam, 0, sizeof(stSetChannelParam));
	stSetChannelParam.VpeCh = VpeCh;
	memcpy(&stSetChannelParam.stVpeParam, pstVpeParam, sizeof(MI_VPE_ChannelPara_t));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40206906, sizeof(stSetChannelParam),
			  &stSetChannelParam, "vpe");
	return s32Ret;
}

MI_S32 MI_VPE_GetChannelParam(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelPara_t *pstVpeParam)
{
	MI_S32 s32Ret = 0xa0078012;
	MI_VPE_GetChannelParam_t stGetChannelParam;

	memset(&stGetChannelParam, 0, sizeof(stGetChannelParam));
	stGetChannelParam.VpeCh = VpeCh;
	memcpy(&stGetChannelParam.stVpeParam, pstVpeParam, sizeof(stGetChannelParam.stVpeParam));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0206907, sizeof(stGetChannelParam),
			  &stGetChannelParam, "vpe");
	if (s32Ret == 0)
		memcpy(pstVpeParam, &stGetChannelParam.stVpeParam, sizeof(stGetChannelParam.stVpeParam));
	return s32Ret;
}

MI_S32 MI_VPE_SetChannelCrop(MI_VPE_CHANNEL VpeCh, MI_SYS_WindowRect_t *pstCropInfo)
{
	MI_S32 s32Ret = 0xa0078012;
	MI_VPE_SetChannelCrop_t stSetChannelCrop;

	memset(&stSetChannelCrop, 0, sizeof(stSetChannelCrop));
	stSetChannelCrop.VpeCh = VpeCh;
	memcpy(&stSetChannelCrop.stCropInfo, pstCropInfo, sizeof(MI_SYS_WindowRect_t));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x400c6908, sizeof(stSetChannelCrop),
			  &stSetChannelCrop, "vpe");
	return s32Ret;
}

MI_S32 MI_VPE_GetChannelCrop(MI_VPE_CHANNEL VpeCh, MI_SYS_WindowRect_t *pstCropInfo)
{
	MI_S32 s32Ret = 0xa0078012;
	MI_VPE_GetChannelCrop_t stGetChannelCrop;

	memset(&stGetChannelCrop, 0, sizeof(stGetChannelCrop));
	stGetChannelCrop.VpeCh = VpeCh;
	memcpy(&stGetChannelCrop.stCropInfo, pstCropInfo, sizeof(stGetChannelCrop.stCropInfo));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc00c6909, sizeof(stGetChannelCrop),
			  &stGetChannelCrop, "vpe");
	if (s32Ret == 0)
		memcpy(pstCropInfo, &stGetChannelCrop.stCropInfo, sizeof(stGetChannelCrop.stCropInfo));
	return s32Ret;
}

MI_S32 MI_VPE_GetChannelRegionLuma(MI_VPE_CHANNEL VpeCh, MI_VPE_RegionInfo_t *pstRegionInfo, MI_U32 *pu32LumaData, MI_S32 s32MilliSec)
{
	MI_S32 s32Ret = 0xa0078012;
	MI_VPE_GetChannelRegionLuma_t stGetChannelRegionLuma;

	

	if (pstRegionInfo->u32RegionNum > 6)
		return 0xa0078003;
	memset(&stGetChannelRegionLuma, 0, sizeof(stGetChannelRegionLuma));
	stGetChannelRegionLuma.VpeCh = VpeCh;
	stGetChannelRegionLuma.s32MilliSec = s32MilliSec;
	stGetChannelRegionLuma.u32RegionNum = pstRegionInfo->u32RegionNum;
	memcpy(stGetChannelRegionLuma.astWinRect, pstRegionInfo->pstWinRect,
	       pstRegionInfo->u32RegionNum * sizeof(MI_SYS_WindowRect_t));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc054690a, sizeof(stGetChannelRegionLuma),
			  &stGetChannelRegionLuma, "vpe");
	if (s32Ret == 0)
		memcpy(pu32LumaData, stGetChannelRegionLuma.au32LumaData,
		       pstRegionInfo->u32RegionNum * sizeof(MI_U32));
	return s32Ret;
}

MI_S32 MI_VPE_SetChannelRotation(MI_VPE_CHANNEL VpeCh, MI_SYS_Rotate_e eType)
{
	MI_S32 s32Ret = 0xa0078012;
	MI_VPE_SetChannelRotation_t stSetChannelRotation;

	memset(&stSetChannelRotation, 0, sizeof(stSetChannelRotation));
	stSetChannelRotation.VpeCh = VpeCh;
	stSetChannelRotation.eType = eType;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4008690b, sizeof(stSetChannelRotation),
			  &stSetChannelRotation, "vpe");
	return s32Ret;
}

MI_S32 MI_VPE_GetChannelRotation(MI_VPE_CHANNEL VpeCh, MI_SYS_Rotate_e *pType)
{
	MI_S32 s32Ret = 0xa0078012;
	MI_VPE_GetChannelRotation_t stGetChannelRotation;

	memset(&stGetChannelRotation, 0, sizeof(stGetChannelRotation));
	stGetChannelRotation.VpeCh = VpeCh;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc008690c, sizeof(stGetChannelRotation),
			  &stGetChannelRotation, "vpe");
	if (s32Ret == 0)
		*pType = stGetChannelRotation.Type;
	return s32Ret;
}

MI_S32 MI_VPE_EnablePort(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort)
{
	MI_S32 s32Ret = 0xa0078012;
	MI_VPE_EnablePort_t stEnablePort;

	memset(&stEnablePort, 0, sizeof(stEnablePort));
	stEnablePort.VpeCh = VpeCh;
	stEnablePort.VpePort = VpePort;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4008690d, sizeof(stEnablePort),
			  &stEnablePort, "vpe");
	return s32Ret;
}

MI_S32 MI_VPE_DisablePort(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort)
{
	MI_S32 s32Ret = 0xa0078012;
	MI_VPE_DisablePort_t stDisablePort;

	memset(&stDisablePort, 0, sizeof(stDisablePort));
	stDisablePort.VpeCh = VpeCh;
	stDisablePort.VpePort = VpePort;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4008690e, sizeof(stDisablePort),
			  &stDisablePort, "vpe");
	return s32Ret;
}

MI_S32 MI_VPE_SetPortMode(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_VPE_PortMode_t *pstVpeMode)
{
	MI_S32 s32Ret = 0xa0078012;
	MI_VPE_SetPortMode_t stSetPortMode;

	memset(&stSetPortMode, 0, sizeof(stSetPortMode));
	stSetPortMode.VpeCh = VpeCh;
	stSetPortMode.VpePort = VpePort;
	memcpy(&stSetPortMode.stVpeMode, pstVpeMode, sizeof(stSetPortMode.stVpeMode));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4018690f, sizeof(stSetPortMode),
			  &stSetPortMode, "vpe");
	return s32Ret;
}

MI_S32 MI_VPE_GetPortMode(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_VPE_PortMode_t *pstVpeMode)
{
	MI_S32 s32Ret = 0xa0078012;
	MI_VPE_GetPortMode_t stGetPortMode;

	memset(&stGetPortMode, 0, sizeof(stGetPortMode));
	stGetPortMode.VpeCh = VpeCh;
	stGetPortMode.VpePort = VpePort;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0186910, sizeof(stGetPortMode),
			  &stGetPortMode, "vpe");
	if (s32Ret == 0)
		memcpy(pstVpeMode, &stGetPortMode.stVpeMode, sizeof(stGetPortMode.stVpeMode));
	return s32Ret;
}

MI_S32 MI_VPE_SetPortCrop(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstOutCropInfo)
{
	MI_S32 s32Ret = 0xa0078012;
	MI_VPE_SetPortCrop_t stSetPortCrop;

	memset(&stSetPortCrop, 0, sizeof(stSetPortCrop));
	stSetPortCrop.VpeCh = VpeCh;
	stSetPortCrop.VpePort = VpePort;
	memcpy(&stSetPortCrop.stOutCropInfo, pstOutCropInfo, sizeof(stSetPortCrop.stOutCropInfo));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40106911, sizeof(stSetPortCrop),
			  &stSetPortCrop, "vpe");
	return s32Ret;
}

MI_S32 MI_VPE_GetPortCrop(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstOutCropInfo)
{
	MI_S32 s32Ret = 0xa0078012;
	MI_VPE_GetPortCrop_t stGetPortCrop;

	memset(&stGetPortCrop, 0, sizeof(stGetPortCrop));
	stGetPortCrop.VpeCh = VpeCh;
	stGetPortCrop.VpePort = VpePort;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0106912, sizeof(stGetPortCrop),
			  &stGetPortCrop, "vpe");
	if (s32Ret == 0)
		memcpy(pstOutCropInfo, &stGetPortCrop.stOutCropInfo, sizeof(stGetPortCrop.stOutCropInfo));
	return s32Ret;
}

MI_S32 MI_VPE_SetPortShowPosition(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstPortPositionInfo)
{
	MI_S32 s32Ret = 0xa0078012;
	MI_VPE_PortPosition_t stPortPositionInfo;

	memset(&stPortPositionInfo, 0, sizeof(stPortPositionInfo));
	stPortPositionInfo.VpeCh = VpeCh;
	stPortPositionInfo.VpePort = VpePort;
	memcpy(&stPortPositionInfo.stPortPositionInfo, pstPortPositionInfo, sizeof(stPortPositionInfo.stPortPositionInfo));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40106913, sizeof(stPortPositionInfo),
			  &stPortPositionInfo, "vpe");
	return s32Ret;
}

MI_S32 MI_VPE_GetPortShowPosition(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstPortPositionInfo)
{
	MI_S32 s32Ret = 0xa0078012;
	MI_VPE_PortPosition_t stPortPositionInfo;

	memset(&stPortPositionInfo, 0, sizeof(stPortPositionInfo));
	stPortPositionInfo.VpeCh = VpeCh;
	stPortPositionInfo.VpePort = VpePort;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0106914, sizeof(stPortPositionInfo),
			  &stPortPositionInfo, "vpe");
	if (s32Ret == 0)
		memcpy(pstPortPositionInfo, &stPortPositionInfo.stPortPositionInfo, sizeof(stPortPositionInfo.stPortPositionInfo));
	return s32Ret;
}

MI_S32 MI_VPE_SetIspApiData(MI_VPE_IspApiHeader_t *pstIspDataHeader, void *pVirData)
{
	MI_S32 s32Ret = 0xa0078012;
	MI_VPE_IspApiData_t stSetIspApiData;

	memset(&stSetIspApiData, 0, sizeof(stSetIspApiData));
	stSetIspApiData.stIspApiDataHeader.u32Channel = pstIspDataHeader->u32Channel;
	stSetIspApiData.stIspApiDataHeader.u32CtrlID = pstIspDataHeader->u32CtrlID;
	stSetIspApiData.stIspApiDataHeader.u32DataLen = pstIspDataHeader->u32DataLen;
	stSetIspApiData.stIspApiDataHeader.u32HeadSize = pstIspDataHeader->u32HeadSize;
	stSetIspApiData.stIspApiDataHeader.s32Ret = pstIspDataHeader->s32Ret;
	stSetIspApiData.pVirData = pVirData;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40186915, sizeof(stSetIspApiData),
			  &stSetIspApiData, "vpe");
	return s32Ret;
}

MI_S32 MI_VPE_GetIspApiData(MI_VPE_IspApiHeader_t *pstIspDataHeader, void *pVirData)
{
	MI_S32 s32Ret = 0xa0078012;
	MI_VPE_IspApiData_t stGetIspApiData;

	memset(&stGetIspApiData, 0, sizeof(stGetIspApiData));
	stGetIspApiData.stIspApiDataHeader.u32Channel = pstIspDataHeader->u32Channel;
	stGetIspApiData.stIspApiDataHeader.u32CtrlID = pstIspDataHeader->u32CtrlID;
	stGetIspApiData.stIspApiDataHeader.u32DataLen = pstIspDataHeader->u32DataLen;
	stGetIspApiData.stIspApiDataHeader.u32HeadSize = pstIspDataHeader->u32HeadSize;
	stGetIspApiData.stIspApiDataHeader.s32Ret = pstIspDataHeader->s32Ret;
	stGetIspApiData.pVirData = pVirData;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40186916, sizeof(stGetIspApiData),
			  &stGetIspApiData, "vpe");
	return s32Ret;
}

MI_S32 MI_VPE_SkipFrame(MI_VPE_CHANNEL VpeCh, MI_U32 u32FrameNum)
{
	MI_S32 s32Ret = 0xa0078012;
	MI_VPE_SkipFrame_t stSkipFrame;

	memset(&stSkipFrame, 0, sizeof(stSkipFrame));
	stSkipFrame.VpeCh = VpeCh;
	stSkipFrame.u32SkipFrameNum = u32FrameNum;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086917, sizeof(stSkipFrame),
			  &stSkipFrame, "vpe");
	return s32Ret;
}

MI_S32 MI_VPE_Alloc_IspDataBuf(MI_U32 u32Size, void **pUserVirAddr)
{
	MI_S32 s32Ret = 0xa0078012;
	MI_VPE_AllocIspData_t stIspData;

	memset(&stIspData, 0, sizeof(stIspData));
	stIspData.u32Size = u32Size;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0086918, sizeof(stIspData), &stIspData, "vpe");
	*pUserVirAddr = stIspData.pUserVirAddr;
	return s32Ret;
}

MI_S32 MI_VPE_Free_IspDataBuf(void *pUserBuf)
{
	MI_S32 s32Ret = 0xa0078012;
	void **ppUserBuf = &pUserBuf;

	

	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046919, sizeof(pUserBuf), ppUserBuf, "vpe");
	return s32Ret;
}
