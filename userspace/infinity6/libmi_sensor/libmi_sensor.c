/*
 * libmi_sensor.so for SigmaStar infinity6 (SSC323, SSC325), rebuilt from SigmaStar's
 * library, with the same exports.
 */
#include "libmi_sensor.h"
#include "mi_ioctl.h"

HIDDEN int midev_fd = -1;
HIDDEN MI_U8 g_12050[168] = "Sigmastar Module version: project_commit.7b7bb9706 sdk_commit.7b7bb9706/home/zhiyong.fan/work/alkaid/I6/develop_i6_ipc_Macaron-ALPHA023-0531 build_time.20200730093932";
HIDDEN MI_U8 *g_12118;

HIDDEN extern MI_U8 g_12050[168];
HIDDEN extern MI_U8 *g_12118;

int _MI_WRAPPER_DEVICE_Open(void)
{
	g_12118 = g_12050;
	if (midev_fd == -1) {
		midev_fd = open("/dev/mi_sensor", O_RDWR);
	}
	if (midev_fd < 0)
		printf("[%s] failed to open %s!(%s)\n", "sensor", "/dev/mi/sensor", strerror(errno));
	return midev_fd;
}

MI_S32 MI_SNR_Enable(MI_SNR_PAD_ID_e ePADId)
{
	MI_S32 s32Ret = 0xa01b2012;
	MI_SNR_Enable_t stSnrEnable;

	memset(&stSnrEnable, 0, sizeof(stSnrEnable));
	stSnrEnable.eSnrPadId = ePADId;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046900, sizeof(stSnrEnable), &stSnrEnable, "sensor");
	return s32Ret;
}

MI_S32 MI_SNR_Disable(MI_SNR_PAD_ID_e ePADId)
{
	MI_S32 s32Ret = 0xa01b2012;
	MI_SNR_Disable_t stSnrDisable;

	memset(&stSnrDisable, 0, sizeof(stSnrDisable));
	stSnrDisable.eSnrPadId = ePADId;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40046901, sizeof(stSnrDisable), &stSnrDisable, "sensor");
	return s32Ret;
}

MI_S32 MI_SNR_GetPadInfo(MI_SNR_PAD_ID_e ePADId, MI_SNR_PADInfo_t *pstPadInfo)
{
	MI_S32 s32Ret = 0xa01b2012;
	struct {
		MI_SNR_PAD_ID_e eSnrPadId;
		MI_SNR_PADInfo_t stPadInfo;
	} stSnrGetPadInfo;

	memset(&stSnrGetPadInfo, 0, sizeof(stSnrGetPadInfo));
	stSnrGetPadInfo.eSnrPadId = ePADId;
	memcpy(&stSnrGetPadInfo.stPadInfo, pstPadInfo, sizeof(stSnrGetPadInfo.stPadInfo));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0346902,
			  sizeof(stSnrGetPadInfo), &stSnrGetPadInfo, "sensor");
	if (s32Ret == 0)
		memcpy(pstPadInfo, &stSnrGetPadInfo.stPadInfo, sizeof(stSnrGetPadInfo.stPadInfo));
	return s32Ret;
}

MI_S32 MI_SNR_GetPlaneInfo(MI_SNR_PAD_ID_e ePADId, MI_U32 u32PlaneID, MI_SNR_PlaneInfo_t *pstPlaneInfo)
{
	MI_S32 s32Ret = 0xa01b2012;
	struct {
		MI_SNR_PAD_ID_e eSnrPadId;
		MI_U32 u32PlaneId;
		MI_SNR_PlaneInfo_t stPlaneInfo;
	} stSnrGetPlaneInfo;

	memset(&stSnrGetPlaneInfo, 0, sizeof(stSnrGetPlaneInfo));
	stSnrGetPlaneInfo.eSnrPadId = ePADId;
	stSnrGetPlaneInfo.u32PlaneId = u32PlaneID;
	memcpy(&stSnrGetPlaneInfo.stPlaneInfo, pstPlaneInfo, sizeof(stSnrGetPlaneInfo.stPlaneInfo));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0406903, sizeof(stSnrGetPlaneInfo),
			  &stSnrGetPlaneInfo, "sensor");
	if (s32Ret == 0)
		memcpy(pstPlaneInfo, &stSnrGetPlaneInfo.stPlaneInfo, sizeof(stSnrGetPlaneInfo.stPlaneInfo));
	return s32Ret;
}

MI_S32 MI_SNR_GetFps(MI_SNR_PAD_ID_e ePADId, MI_U32 *pFps)
{
	MI_S32 s32Ret = 0xa01b2012;
	MI_SNR_GetFps_t stSnrGetFps;

	memset(&stSnrGetFps, 0, sizeof(stSnrGetFps));
	stSnrGetFps.eSnrPadId = ePADId;
	memcpy(&stSnrGetFps.u32Fps, pFps, sizeof(stSnrGetFps.u32Fps));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0086904,
			  sizeof(stSnrGetFps), &stSnrGetFps, "sensor");
	if (s32Ret == 0)
		memcpy(pFps, &stSnrGetFps.u32Fps, sizeof(stSnrGetFps.u32Fps));
	return s32Ret;
}

MI_S32 MI_SNR_SetFps(MI_SNR_PAD_ID_e ePADId, MI_U32 u32Fps)
{
	MI_S32 s32Ret = 0xa01b2012;
	MI_SNR_SetFps_t stSnrSetFps;

	memset(&stSnrSetFps, 0, sizeof(stSnrSetFps));
	stSnrSetFps.eSnrPadId = ePADId;
	stSnrSetFps.u32Fps = u32Fps;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x40086905, sizeof(stSnrSetFps), &stSnrSetFps, "sensor");
	return s32Ret;
}

MI_S32 MI_SNR_GetBT656SrcType(MI_SNR_PAD_ID_e ePADId, MI_U32 u32PlaneID, MI_SNR_Anadec_SrcType_e *psttype)
{
	MI_S32 s32Ret = 0xa01b2012;
	MI_SNR_GetBT656SrcType_t stSnrGetBT656SrcType;

	memset(&stSnrGetBT656SrcType, 0, sizeof(stSnrGetBT656SrcType));
	stSnrGetBT656SrcType.eSnrPadId = ePADId;
	stSnrGetBT656SrcType.u32PlaneId = u32PlaneID;
	memcpy(&stSnrGetBT656SrcType.stSrcType, psttype, sizeof(MI_SNR_Anadec_SrcType_e));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc00c6906, sizeof(stSnrGetBT656SrcType),
			  &stSnrGetBT656SrcType, "sensor");
	if (s32Ret == 0)
		memcpy(psttype, &stSnrGetBT656SrcType.stSrcType, sizeof(MI_SNR_Anadec_SrcType_e));
	return s32Ret;
}

MI_S32 MI_SNR_QueryResCount(MI_SNR_PAD_ID_e ePADId, MI_U32 *pu32ResCount)
{
	MI_S32 s32Ret = 0xa01b2012;
	MI_SNR_QueryResCount_t stSnrQureyResCnt;

	memset(&stSnrQureyResCnt, 0, sizeof(stSnrQureyResCnt));
	stSnrQureyResCnt.eSnrPadId = ePADId;
	memcpy(&stSnrQureyResCnt.u32ResCount, pu32ResCount, sizeof(MI_U32));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc0086907, sizeof(stSnrQureyResCnt),
			  &stSnrQureyResCnt, "sensor");
	if (s32Ret == 0)
		memcpy(pu32ResCount, &stSnrQureyResCnt.u32ResCount, sizeof(MI_U32));
	return s32Ret;
}

MI_S32 MI_SNR_GetRes(MI_SNR_PAD_ID_e ePADId, MI_U8 u8ResIdx, MI_SNR_Res_t *pstRes)
{
	MI_S32 s32Ret = 0xa01b2012;
	MI_SNR_GetRes_t stSnrGetRes;

	memset(&stSnrGetRes, 0, sizeof(stSnrGetRes));
	stSnrGetRes.eSnrPadId = ePADId;
	stSnrGetRes.u8ResIndex = u8ResIdx;
	memcpy(&stSnrGetRes.stSnrRes, pstRes, sizeof(MI_SNR_Res_t));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc03c6908, sizeof(stSnrGetRes),
			  &stSnrGetRes, "sensor");
	if (s32Ret == 0)
		memcpy(pstRes, &stSnrGetRes.stSnrRes, sizeof(MI_SNR_Res_t));
	return s32Ret;
}

MI_S32 MI_SNR_GetCurRes(MI_SNR_PAD_ID_e ePADId, MI_U8 *pu8CurResIdx, MI_SNR_Res_t *pstCurRes)
{
	MI_S32 s32Ret = 0xa01b2012;
	MI_SNR_GetCurRes_t stSnrGetCurRes;

	memset(&stSnrGetCurRes, 0, sizeof(stSnrGetCurRes));
	stSnrGetCurRes.eSnrPadId = ePADId;
	stSnrGetCurRes.u8ResIndex = *pu8CurResIdx;
	memcpy(&stSnrGetCurRes.stSnrRes, pstCurRes, sizeof(MI_SNR_Res_t));
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc03c6909, sizeof(stSnrGetCurRes),
			  &stSnrGetCurRes, "sensor");
	if (s32Ret == 0)
		memcpy(pstCurRes, &stSnrGetCurRes.stSnrRes, sizeof(MI_SNR_Res_t));
	

	if (s32Ret == 0)
		*pu8CurResIdx = stSnrGetCurRes.u8ResIndex;
	return s32Ret;
}

MI_S32 MI_SNR_SetRes(MI_SNR_PAD_ID_e ePADId, MI_U8 u8ResIdx)
{
	MI_S32 s32Ret = 0xa01b2012;
	MI_SNR_SetRes_t stSnrSetRes;

	memset(&stSnrSetRes, 0, sizeof(stSnrSetRes));
	stSnrSetRes.eSnrPadId = ePADId;
	stSnrSetRes.u8ResIndex = u8ResIdx;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4008690a, sizeof(stSnrSetRes), &stSnrSetRes, "sensor");
	return s32Ret;
}

MI_S32 MI_SNR_SetOrien(MI_SNR_PAD_ID_e ePADId, MI_BOOL bMirror, MI_BOOL bFlip)
{
	MI_S32 s32Ret = 0xa01b2012;
	MI_SNR_SetOrien_t stSnrSetOrien;

	memset(&stSnrSetOrien, 0, sizeof(stSnrSetOrien));
	stSnrSetOrien.eSnrPadId = ePADId;
	stSnrSetOrien.bMirror = bMirror;
	stSnrSetOrien.bFlip = bFlip;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4008690b,
			  sizeof(stSnrSetOrien), &stSnrSetOrien, "sensor");
	return s32Ret;
}

MI_S32 MI_SNR_GetOrien(MI_SNR_PAD_ID_e ePADId, MI_BOOL *bMirror, MI_BOOL *bFlip)
{
	MI_S32 s32Ret = 0xa01b2012;
	MI_SNR_GetOrien_t stSnrGetOrien;

	memset(&stSnrGetOrien, 0, sizeof(stSnrGetOrien));
	stSnrGetOrien.eSnrPadId = ePADId;
	stSnrGetOrien.bFlip = *bFlip;
	stSnrGetOrien.bMirror = *bMirror;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc008690c, sizeof(stSnrGetOrien),
			  &stSnrGetOrien, "sensor");
	if (s32Ret == 0) {
		*bFlip = stSnrGetOrien.bFlip;
		*bMirror = stSnrGetOrien.bMirror;
	}
	return s32Ret;
}

MI_S32 MI_SNR_SetPlaneMode(MI_SNR_PAD_ID_e ePADId, MI_BOOL bEnable)
{
	MI_S32 s32Ret = 0xa01b2012;
	MI_SNR_SetPlaneMode_t stSnrSetPlaneMode;

	memset(&stSnrSetPlaneMode, 0, sizeof(stSnrSetPlaneMode));
	stSnrSetPlaneMode.eSnrPadId = ePADId;
	stSnrSetPlaneMode.bEnable = bEnable;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0x4008690d, sizeof(stSnrSetPlaneMode), &stSnrSetPlaneMode, "sensor");
	return s32Ret;
}

MI_S32 MI_SNR_GetPlaneMode(MI_SNR_PAD_ID_e ePADId, MI_BOOL *pbEnable)
{
	MI_S32 s32Ret = 0xa01b2012;
	MI_SNR_GetPlaneMode_t stSnrGetPlaneMode;

	memset(&stSnrGetPlaneMode, 0, sizeof(stSnrGetPlaneMode));
	stSnrGetPlaneMode.eSnrPadId = ePADId;
	stSnrGetPlaneMode.bEnable = *pbEnable;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc008690e,
			  sizeof(stSnrGetPlaneMode), &stSnrGetPlaneMode, "sensor");
	if (s32Ret == 0)
		*pbEnable = stSnrGetPlaneMode.bEnable;
	return s32Ret;
}

MI_S32 MI_SNR_CustFunction(MI_SNR_PAD_ID_e ePADId, MI_U32 u32CmdId, MI_U32 u32DataSize,
			   void *pCustData, MI_SNR_CUST_DIR_e eDir)
{
	MI_S32 s32Ret = 0xa01b2012;
	MI_SNR_CustFunc_t stSnrCustFunc;

	memset(&stSnrCustFunc, 0, sizeof(stSnrCustFunc));
	stSnrCustFunc.eSnrPadId = ePADId;
	stSnrCustFunc.u32CmdId = u32CmdId;
	stSnrCustFunc.u32DataSize = u32DataSize;
	stSnrCustFunc.eDir = eDir;
	stSnrCustFunc.pCustData = pCustData;
	s32Ret = MI_IOCTL(_MI_WRAPPER_DEVICE_Open(), 0xc014690f,
			  sizeof(stSnrCustFunc), &stSnrCustFunc, "sensor");
	return s32Ret;
}
