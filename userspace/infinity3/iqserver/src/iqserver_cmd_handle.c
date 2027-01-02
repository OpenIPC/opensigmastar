#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "iqserver.h"
#include "iqserver_cali_func.h"
#include "iqserver_cfg_handle.h"
#include "iqserver_cmd_handle.h"
#include "iqserver_mi.h"
#include "iqserver_net_fun.h"
#include "iqserver_type.h"
#include "iqserver_util.h"
#include "mi_isp.h"

#define VENC_CHN 6
#define VI_CHN 2
#define CONFIG_BUF_SIZE 32000
#define API_BUF_SIZE 102400
/* the longest request is a calibration file of 76 KB */
#define CMD_LEN_MAX (1024 * 1024)

/* answers to ID_API_COMMON_FILE_ID */
#define FILE_ID_INFINITY 0x6d65031b
#define FILE_ID_INFINITY3 0x6d65031c

/* camera modes: format of the pictures that GetPictureData returns */
enum {
	MODE_YUV422 = 0,
	MODE_YUV420 = 1,
	MODE_RAW = 2,
	MODE_YC = 3,
	MODE_STS = 4,
	MODE_JPEG = 5,
	MODE_MAX = 6,
};

/* parameter n is missing, or not completely inside the request */
#define NO_PARAM(n, size) (paramArray[n] == NULL || CmdBuf + CmdLen - paramArray[n] < (int)(size))

static int CurrentMode;
static int CurrentViChn;
int g_jpeg_pixelFormat = COLOR_FormatYUV420SemiPlanar;

/* addresses of the parameters of a request; -1 when its table of offsets is wrong */
static int GetParams(char *CmdBuf, int CmdLen, char *paramArray[IQ_PARAM_MAX])
{
	U16 paramNum;
	U32 *paramOffset = (U32 *)(CmdBuf + 4);
	int DataLen, i;

	if (CmdLen < 4)
		return -1;
	paramNum = *(U16 *)(CmdBuf + 2);
	DataLen = CmdLen - 4 - paramNum * 4;
	if (paramNum > IQ_PARAM_MAX || DataLen < 0)
		return -1;
	for (i = 0; i < paramNum; i++) {
		if (paramOffset[i] > DataLen)
			return -1;
		paramArray[i] = CmdBuf + 4 + paramNum * 4 + paramOffset[i];
	}
	return 0;
}

int MiSetViChnAtrribute(S32 viChn, PixelFormat_e PixFormat, ChannelMode_e Mode)
{
	ViChnAttr_t attr;
	int ret;

	attr.mode = Mode;
	attr.pixFormat = PixFormat;
	attr.destSize.width = g_width;
	attr.destSize.height = g_height;
	ret = MI_VI_SetChnAttr(viChn, &attr);
	if (ret != 0)
		printf("[%s][%s] MI_VI_SetChnAttr failed \n", __FILE__, __func__);
	return ret;
}

int MiSetVencChnAtrribute(VideoPlayLoadType_e PayLoadType)
{
	VencChnAttr_t vencAttr;
	int ret;

	vencAttr.veAttr.sourceWidth = g_width;
	vencAttr.veAttr.sourceHeight = g_height;
	if (PayLoadType == VIDEO_PLAYLOAD_JPEG) {
		vencAttr.veAttr.enType = VIDEO_PLAYLOAD_JPEG;
		vencAttr.veAttr.srcPixFormat = g_jpeg_pixelFormat;
		vencAttr.veAttr.mode = TUNNEL_MODE;
		vencAttr.veAttr.attrJpeg.qfactor = 60;
	} else {
		vencAttr.veAttr.enType = VIDEO_PLAYLOAD_H264;
		vencAttr.veAttr.srcPixFormat = COLOR_FormatYUV420SemiPlanar;
		vencAttr.veAttr.mode = TUNNEL_MODE;
		vencAttr.veAttr.attrH264.profile = PROFILE_BASELINE;
		vencAttr.veAttr.dstFrmRate = 30;
		vencAttr.rcAttr.controlRate = Video_ControlRateConstant;
		vencAttr.rcAttr.type.h264Cbr.bitrate = 2000000;
		vencAttr.rcAttr.type.h264Cbr.gop = 60;
	}

	ret = MI_VENC_CreateChn(VENC_CHN, &vencAttr);
	if (ret != 0)
		printf("[%s][%s] MI_VI_SetChnAttr failed \n", __FILE__, __func__);
	return ret;
}

int EnableOpMode(S32 viChn, PixelFormat_e PixFormat, VideoPlayLoadType_e PayLoadType, ChannelMode_e Mode)
{
	int ret;
	VencParamJpeg_t JpgParam;
	Chn_t SrcChn, DestChn;

	JpgParam.qfactor = 90;
	memset(JpgParam.YQt, 1, sizeof(JpgParam.YQt));
	memset(JpgParam.CQt, 1, sizeof(JpgParam.CQt));

	CurrentViChn = viChn;
	MiSetViChnAtrribute(viChn, PixFormat, Mode);
	ret = MI_VI_EnableChn(viChn);
	if (ret != 0) {
		printf("[%s][%s] MI_VI_EnableChn failed \n", __FILE__, __func__);
		return -1;
	}

	if (Mode == TUNNEL_MODE) {
		MiSetVencChnAtrribute(PayLoadType);
		MI_VENC_SetJpegParam(VENC_CHN, &JpgParam);
		SrcChn.chnType = VI_CHANNEL;
		SrcChn.chnID = viChn;
		DestChn.chnType = VENC_CHANNEL;
		DestChn.chnID = VENC_CHN;
		MI_SYS_Bind(&SrcChn, &DestChn);
		MI_VENC_StartRecvPic(VENC_CHN);
	}
	return 0;
}

int DisableOpMode(void)
{
	Chn_t SrcChn, DestChn;

	if (CurrentMode == MODE_JPEG) {
		MI_VENC_StopRecvPic(VENC_CHN);
		SrcChn.chnType = VI_CHANNEL;
		SrcChn.chnID = CurrentViChn;
		DestChn.chnType = VENC_CHANNEL;
		DestChn.chnID = VENC_CHN;
		MI_SYS_UnBind(&SrcChn, &DestChn);
		MI_VENC_DestroyChn(VENC_CHN);
	}
	if (MI_VI_DisableChn(CurrentViChn) != 0) {
		printf("[%s][%s] MI_VI_DisableChn failed \n", __FILE__, __func__);
		return -1;
	}
	return 0;
}

int GetConfigData(char *CmdBuf, int CmdLen, char *GetBuf, int *GetLen, IQ_RESPONSE_CODE_E *ResCode)
{
	int ret;
	CameraTuningCmdType_t CameraTuningCmd;
	int *CmdData = (int *)CmdBuf;
	unsigned int CmdLength = 512;

	printf("[%s][%s] start \n", __FILE__, __func__);
	if (CmdBuf == NULL || CmdLen <= 0 || GetBuf == NULL || ResCode == NULL)
		return -1;
	if (CmdLen < 2 * (int)sizeof(int)) {
		printf("[%s][%s] param error cmdlen=%d\n", __FILE__, __func__, CmdLen);
		*ResCode = IQ_RES_ERROR;
		return -1;
	}

	CameraTuningCmd.nCommand = CmdData[1];
	/* the answer may be longer than the request */
	memcpy(GetBuf, CmdBuf, CmdLen < CONFIG_BUF_SIZE ? CmdLen : CONFIG_BUF_SIZE);
	CameraTuningCmd.pCmdBuffer = GetBuf;
	CameraTuningCmd.pCmdLength = &CmdLength;
	CameraTuningCmd.nCmdError = 0;
	ret = MI_ISP_GetCameraTuningCommand(0, &CameraTuningCmd);
	if (ret != 0 || CameraTuningCmd.nCmdError != 0 || CameraTuningCmd.pCmdLength == NULL ||
		*CameraTuningCmd.pCmdLength > CONFIG_BUF_SIZE) {
		printf("[%s][%s] MI_ISP_GetCameraTuningCommand failed,ret=0x%x,nCmdError=0x%x \n", __FILE__, __func__,
			ret, CameraTuningCmd.nCmdError);
		*ResCode = IQ_RES_ERROR;
		return -1;
	}
	printf("[%s][%s] pCmdLength=0x%x\n", __FILE__, __func__, *CameraTuningCmd.pCmdLength);
	*GetLen = *CameraTuningCmd.pCmdLength;
	if (CameraTuningCmd.pCmdBuffer != GetBuf)
		memcpy(GetBuf, CameraTuningCmd.pCmdBuffer, *GetLen);
	*ResCode = IQ_RES_OK;
	printf("[%s][%s] end \n", __FILE__, __func__);
	return 0;
}

int SetConfigData(char *CmdBuf, int CmdLen, IQ_RESPONSE_CODE_E *ResCode)
{
	int ret;
	CameraTuningCmdType_t CameraTuningCmd;
	int *CmdData = (int *)CmdBuf;
	unsigned int CmdLength = CmdLen / sizeof(int);

	printf("[%s][%s] start \n", __FILE__, __func__);
	if (CmdBuf == NULL || CmdLen <= 0 || ResCode == NULL)
		return -1;
	if (CmdLen < 2 * (int)sizeof(int)) {
		printf("[%s][%s] param error cmdlen=%d\n", __FILE__, __func__, CmdLen);
		*ResCode = IQ_RES_ERROR;
		return -1;
	}

	CameraTuningCmd.nCommand = CmdData[1];
	CameraTuningCmd.pCmdBuffer = CmdBuf;
	CameraTuningCmd.pCmdLength = &CmdLength;
	CameraTuningCmd.nCmdError = 0;
	printf("[%s][%s] pCmdLength=0x%x\n", __FILE__, __func__, *CameraTuningCmd.pCmdLength);
	ret = MI_ISP_SetCameraTuningCommand(0, &CameraTuningCmd);
	if (ret != 0 || CameraTuningCmd.nCmdError != 0) {
		printf("[%s][%s] MI_ISP_SetCameraTuningCommand failed,ret=0x%x,nCmdError=0x%x \n", __FILE__, __func__,
			ret, CameraTuningCmd.nCmdError);
		*ResCode = IQ_RES_ERROR;
		return -1;
	}
	*ResCode = IQ_RES_OK;
	printf("[%s][%s] end \n", __FILE__, __func__);
	return 0;
}

int SetCameraMode(char *CmdBuf, int CmdLen, IQ_RESPONSE_CODE_E *ResCode)
{
	int ret;
	int *CmdData = (int *)CmdBuf;
	int CmdLength = CmdLen / sizeof(int);

	printf("[%s][%s] start \n", __FILE__, __func__);
	if (CmdBuf == NULL || CmdLength < 2 || ResCode == NULL)
		return -1;
	if (CmdData[0] < 0 || CmdData[0] >= MODE_MAX) {
		printf("[%s][%s] Error parameter mode failed \n", __FILE__, __func__);
		return -1;
	}
	if (DisableOpMode() != 0)
		return -1;

	switch (CmdData[0]) {
	case MODE_YUV422:
		ret = EnableOpMode(VI_CHN, COLOR_FormatYCbYCr, VIDEO_PLAYLOAD_H264, USER_MODE);
		break;
	case MODE_YUV420:
		ret = EnableOpMode(VI_CHN, COLOR_FormatYUV420Planar, VIDEO_PLAYLOAD_H264, USER_MODE);
		break;
	case MODE_RAW:
		ret = EnableOpMode(VI_CHN, COLOR_FormatMstarSensor16bitRaw, VIDEO_PLAYLOAD_H264, USER_MODE);
		break;
	case MODE_YC:
		ret = EnableOpMode(VI_CHN, COLOR_FormatMstarSensor16bitYC, VIDEO_PLAYLOAD_H264, USER_MODE);
		break;
	case MODE_STS:
		ret = EnableOpMode(VI_CHN, COLOR_FormatMstarSensor16bitSTS, VIDEO_PLAYLOAD_H264, USER_MODE);
		break;
	case MODE_JPEG:
		ret = EnableOpMode(VI_CHN, g_jpeg_pixelFormat, VIDEO_PLAYLOAD_JPEG, TUNNEL_MODE);
		break;
	default:
		ret = -1;
		break;
	}
	*ResCode = ret == 0 ? IQ_RES_OK : IQ_RES_ERROR;
	if (ret == 0)
		CurrentMode = CmdData[0];

	printf("[%s][%s] end \n", __FILE__, __func__);
	return ret;
}

int GetCameraMode(char *CmdBuf, int CmdLen, char *GetBuf, int *GetLen, IQ_RESPONSE_CODE_E *ResCode)
{
	int ret = 0;
	int CmdLength = CmdLen / sizeof(int);

	printf("[%s][%s] start \n", __FILE__, __func__);
	if (CmdBuf == NULL || CmdLength < 1 || GetBuf == NULL || ResCode == NULL)
		return ret;

	GetBuf[0] = CurrentMode;
	*GetLen = sizeof(int);
	*ResCode = IQ_RES_OK;
	printf("[%s][%s] end \n", __FILE__, __func__);
	return ret;
}

int GetJpegPictureData(char *GetBuf, int *GetLen)
{
	int ret = 0;
	int TryTimes = 20;
	VencStream_t vencFrame;
	MI_RET miRet;

	while (TryTimes) {
		miRet = MI_VENC_SetISPDebugInfo(VENC_CHN);
		printf("[%s][%s] MI_VENC_SetISPDebugInfo = %d \n", __FILE__, __func__, miRet);
		ret = MI_VENC_GetStream(VENC_CHN, &vencFrame, TRUE);
		if (ret == 0) {
			if (*GetLen < vencFrame.pack.len) {
				printf("[%s][%s] GetBuf is too small \n", __FILE__, __func__);
				ret = -1;
			} else {
				*GetLen = vencFrame.pack.len;
				memcpy(GetBuf, vencFrame.pack.addr, vencFrame.pack.len);
			}
			MI_VENC_ReleaseStream(VENC_CHN, &vencFrame);
			break;
		}
		TryTimes--;
	}
	return ret;
}

int GetOtherPictureData(char *GetBuf, int *GetLen)
{
	int ret = 0;
	int TryTimes = 20;
	VideoFrameInfo_t videoFrame;

	while (TryTimes-- > 0) {
		ret = MI_VI_GetFrame(CurrentViChn, &videoFrame);
		if (ret != 0) {
			continue;
		}
		if (*GetLen < videoFrame.vFrame.bufLen) {
			printf("[%s][%s] GetBuf is too small \n", __FILE__, __func__);
			ret = -1;
		} else {
			*GetLen = videoFrame.vFrame.bufLen;
			memcpy(GetBuf, videoFrame.vFrame.bufAddr, videoFrame.vFrame.bufLen);
		}
		MI_VI_ReleaseFrame(CurrentViChn, &videoFrame);
		break;
	}
	return ret;
}

int GetPictureData(char *CmdBuf, int CmdLen, char *GetBuf, int *GetLen, IQ_RESPONSE_CODE_E *ResCode)
{
	int ret;
	int *CmdData = (int *)CmdBuf;
	int CmdLength = CmdLen / sizeof(int);

	printf("[%s][%s] start \n", __FILE__, __func__);
	if (CmdBuf == NULL || CmdLength < 2 || GetBuf == NULL || ResCode == NULL)
		return -1;
	if (CmdData[0] < 0 || CmdData[0] >= MODE_MAX) {
		printf("[%s][%s] Error parameter mode failed \n", __FILE__, __func__);
		return -1;
	}
	if (CmdData[0] != CurrentMode) {
		printf("[%s][%s] camera is in mode: %d \n", __FILE__, __func__, CurrentMode);
		*ResCode = IQ_RES_ERROR;
		return -1;
	}

	if (CmdData[0] == MODE_JPEG)
		ret = GetJpegPictureData(GetBuf, GetLen);
	else
		ret = GetOtherPictureData(GetBuf, GetLen);
	*ResCode = ret == 0 ? IQ_RES_OK : IQ_RES_ERROR;
	printf("[%s][%s] end \n", __FILE__, __func__);
	return ret;
}

int DownloadFile(char *CmdBuf, int CmdLen, char **GetBuf, int *GetLen, IQ_RESPONSE_CODE_E *ResCode)
{
	printf("\n[%s:%d]\n", __FUNCTION__, 520);

	int ret = -1;
	U16 apiId;
	U16 paramNum;
	U32 paramOffset = 0;
	char *paramArray[IQ_PARAM_MAX] = {0};

	if (GetParams(CmdBuf, CmdLen, paramArray) != 0) {
		printf("[%s][%s] param error cmdlen=%d\n", __FILE__, __func__, CmdLen);
		*ResCode = IQ_RES_ERROR;
		return -1;
	}
	apiId = *(U16 *)CmdBuf;
	paramNum = *(U16 *)(CmdBuf + 2);

	printf("\napiId=%d\n", apiId);
	switch (apiId) {
	case FILE_ID_CALIBRATION_DATA: {
		CaliItem cali_item;
		char *pData = NULL;
		S32 data_size;

		printf("CALIBRATION_DATA\n");
		if (NO_PARAM(0, sizeof(CaliItem))) {
			printf("[%s][%s] CALIBRATION_DATA error param \n", __FILE__, __func__);
			ret = -1;
			break;
		}
		memcpy(&cali_item, paramArray[0], sizeof(CaliItem));
		printf("CaliItem=%d\n", cali_item);
		ret = IQSERVER_load_calibration_data(&pData, &data_size, cali_item);
		if (ret != 0)
			break;
		paramNum = 1;
		*GetLen = 8 + data_size;
		*GetBuf = malloc(*GetLen);
		if (*GetBuf == NULL) {
			free(pData);
			ret = -1;
			break;
		}
		memcpy(*GetBuf, &apiId, 2);
		memcpy(*GetBuf + 2, &paramNum, 2);
		memcpy(*GetBuf + 4, &paramOffset, 4);
		memcpy(*GetBuf + 8, pData, data_size);
		if (pData != NULL)
			free(pData);
		printf("end of CALIBRATION_DATA\n");
		break;
	}
	case FILE_ID_XML_DATA: {
		char *pData = NULL;
		S32 data_size;

		printf("XML_DATA\n");
		ret = IQSERVER_load_xml_data(&pData, &data_size);
		if (ret != -1) {
			paramNum = 1;
			*GetLen = 8 + data_size;
			*GetBuf = malloc(*GetLen);
			if (*GetBuf == NULL) {
				free(pData);
				ret = -1;
				break;
			}
			memcpy(*GetBuf, &apiId, 2);
			memcpy(*GetBuf + 2, &paramNum, 2);
			memcpy(*GetBuf + 4, &paramOffset, 4);
			memcpy(*GetBuf + 8, pData, data_size);
			if (pData != NULL)
				free(pData);
			printf("end of XML_DATA\n");
		} else {
			printf("/data/cfg/I3_ISP_API.xml not found!\n");
		}
		break;
	}
	default:
		break;
	}

	if (ret != 0) {
		printf("[%s][%s] ret=%d \n", __FILE__, __func__, ret);
		*ResCode = IQ_RES_ERROR;
		ret = -1;
	} else {
		*ResCode = IQ_RES_OK;
	}
	printf("[%s][%s] end \n", __FILE__, __func__);
	return ret;
}

int UploadFile(char *CmdBuf, int CmdLen, char *GetBuf, int *GetLen, IQ_RESPONSE_CODE_E *ResCode)
{
	printf("\n[%s:%d]\n", __FUNCTION__, 611);

	int ret = -1;
	U16 apiId;
	U16 paramNum;
	char *paramArray[IQ_PARAM_MAX] = {0};

	if (GetParams(CmdBuf, CmdLen, paramArray) != 0) {
		printf("[%s][%s] param error cmdlen=%d\n", __FILE__, __func__, CmdLen);
		*ResCode = IQ_RES_ERROR;
		return -1;
	}
	apiId = *(U16 *)CmdBuf;
	paramNum = *(U16 *)(CmdBuf + 2);

	printf("\napiId=%d\n", apiId);
	switch (apiId) {
	case FILE_ID_CALIBRATION_DATA:
		printf("CALIBRATION_DATA:upload\n");
		printf("[%s->%d]:\n\n", __FUNCTION__, 633);
		if (NO_PARAM(0, sizeof(CaliItem))) {
			printf("[%s][%s] SET_API_ID_CALIBRATION_SetCaliData error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			char *pData = paramArray[1];
			CaliItem cali_item;
			CaliDataPath datapath;
			CaliDBInfo cali_db;
			S32 data_size = CmdLen - 4 - paramNum * 4 - (int)sizeof(CaliItem);

			if (data_size < 0 || NO_PARAM(1, data_size)) {
				printf("[%s][%s] SET_API_ID_CALIBRATION_SetCaliData error param \n", __FILE__, __func__);
				ret = -1;
				break;
			}
			memcpy(&cali_item, paramArray[0], sizeof(CaliItem));
			printf("paramNum=%d\n", paramNum);
			printf("cali_item=%d\n", cali_item);
			ret = IQSERVER_read_calibration_db(&cali_db);
			if (ret == 0) {
				datapath.item = cali_item;
				ret = IQSERVER_get_cali_data_path(&datapath);
				if (ret == 0) {
					printf("datapath.filepath=%s\n", datapath.filepath);
					ret = IQSERVER_save_calibration_data(pData, data_size, datapath);
				}
			}
		}
		break;
	default:
		break;
	}
	printf("[%s][%s] end \n", __FILE__, __func__);

	if (ret != 0) {
		printf("[%s][%s] ret=%d \n", __FILE__, __func__, ret);
		*ResCode = IQ_RES_ERROR;
		ret = -1;
	} else {
		*ResCode = IQ_RES_OK;
	}
	return ret;
}

int GetApi(char *CmdBuf, int CmdLen, char *GetBuf, int *GetLen, IQ_RESPONSE_CODE_E *ResCode)
{
	int ret = -1;

	printf("[%s][%s] start \n", __FILE__, __func__);
	if (CmdBuf == NULL || CmdLen <= 1 || GetBuf == NULL || ResCode == NULL) {
		printf("[%s][%s] param error cmdlen=%d CmdBuf=%d GetBuf=%d ResCode=%d\n", __FILE__, __func__, CmdLen,
			(int)CmdBuf, (int)GetBuf, (int)ResCode);
		return -1;
	}

	U16 apiId = *(U16 *)CmdBuf;
	U32 nChannel = 0;
	U16 paramNum = 0;
	U32 paramOffset[IQ_PARAM_MAX];

	printf("Get apiid=%d\n", apiId);

	switch (apiId) {
	case ID_API_ISP_ExposureAttr: {
		ExpoAttr_t attr;

		memset(&attr, 0, sizeof(ExpoAttr_t));
		ret = MI_ISP_GetExposureAttr(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(ExpoAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(ExpoAttr_t));
		break;
	}
	case ID_API_ISP_RGBIRExposureAttr: {
		RGBIRExpoAttr_t attr = {0};

		ret = MI_ISP_GetRGBIRExposureAttr(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(RGBIRExpoAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(RGBIRExpoAttr_t));
		break;
	}
	case ID_API_ISP_ExposureStgyProp: {
		U32 Strength, Sensitivity;

		ret = MI_ISP_GetExposureStgyProp(nChannel, &Strength, &Sensitivity);
		paramNum = 2;
		paramOffset[0] = 0;
		paramOffset[1] = sizeof(U32);
		*GetLen = 4 + 2 * 4 + 2 * sizeof(U32);
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 8);
		memcpy(GetBuf + 12, &Strength, sizeof(U32));
		memcpy(GetBuf + 12 + sizeof(U32), &Sensitivity, sizeof(U32));
		break;
	}
	case ID_API_ISP_QueryExposureInfo: {
		ExpoInfo_t pExpInfo;

		memset(&pExpInfo, 0, sizeof(ExpoInfo_t));
		ret = MI_ISP_QueryExposureInfo(nChannel, &pExpInfo);
		paramNum = 1;
		*GetLen = 8 + sizeof(ExpoInfo_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &pExpInfo, sizeof(ExpoInfo_t));
		break;
	}
	case ID_API_ISP_WhiteBalanceAttr: {
		WBAttr_t WBAttr;

		memset(&WBAttr, 0, sizeof(WBAttr_t));
		ret = MI_ISP_GetWhiteBalanceAttr(nChannel, &WBAttr);
		paramNum = 1;
		*GetLen = 8 + sizeof(WBAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &WBAttr, sizeof(WBAttr_t));
		break;
	}
	case ID_API_ISP_WhiteBalanceAttrEX: {
		WBAttrEX_t WBAttr_ex = {0};

		ret = MI_ISP_GetWhiteBalanceAttrEX(nChannel, &WBAttr_ex);
		paramNum = 1;
		*GetLen = 8 + sizeof(WBAttrEX_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &WBAttr_ex, sizeof(WBAttrEX_t));
		break;
	}
	case ID_API_ISP_QueryWBInfo: {
		AwbInfo_t WBInfo = {0};

		ret = MI_ISP_QueryWBInfo(nChannel, &WBInfo);
		paramNum = 1;
		*GetLen = 8 + sizeof(AwbInfo_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &WBInfo, sizeof(AwbInfo_t));
		break;
	}
	case ID_API_ISP_BlackLevel: {
		OBCAttr_t attr;

		ret = MI_ISP_GetBlackLevel(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(OBCAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(OBCAttr_t));
		break;
	}
	case ID_API_ISP_DP: {
		DynamicDPAttr_t attr;

		ret = MI_ISP_GetDP(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(DynamicDPAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(DynamicDPAttr_t));
		break;
	}
	case ID_API_ISP_Crosstalk: {
		CrosstalkAttr_t attr;

		ret = MI_ISP_GetCrosstalk(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(CrosstalkAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(CrosstalkAttr_t));
		break;
	}
	case ID_API_ISP_AntiFalseColor: {
		FalseColorAttr_t attr;

		ret = MI_ISP_GetAntiFalseColor(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(FalseColorAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(FalseColorAttr_t));
		break;
	}
	case ID_API_ISP_AntiFalseColor_EX: {
		FalseColorAttrEX_t attr;

		ret = MI_ISP_GetAntiFalseColor_EX(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(FalseColorAttrEX_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(FalseColorAttrEX_t));
		break;
	}
	case ID_API_ISP_RGBIR: {
		RGBIRAttr_t attr;

		ret = MI_ISP_GetRGBIR(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(RGBIRAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(RGBIRAttr_t));
		break;
	}
	case ID_API_ISP_CCM: {
		RGBMatrixAttr_t attr;

		ret = MI_ISP_GetCCM(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(RGBMatrixAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(RGBMatrixAttr_t));
		break;
	}
	case ID_API_ISP_CCM_EX: {
		RGBMatrixAttrEX_t attr;

		ret = MI_ISP_GetCCM_EX(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(RGBMatrixAttrEX_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(RGBMatrixAttrEX_t));
		break;
	}
	case ID_API_ISP_Saturation: {
		SaturationAttr_t attr;

		ret = MI_ISP_GetSaturation(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(SaturationAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(SaturationAttr_t));
		break;
	}
	case ID_API_ISP_ColorToGray: {
		ColorToGrayAttr_t attr;

		ret = MI_ISP_GetColorToGray(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(ColorToGrayAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(ColorToGrayAttr_t));
		break;
	}
	case ID_API_ISP_ACM: {
		ACMAttr_t attr;

		ret = MI_ISP_GetACM(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(ACMAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(ACMAttr_t));
		break;
	}
	case ID_API_ISP_HSV: {
		HSVAttr_t attr;

		ret = MI_ISP_GetHSV(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(HSVAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(HSVAttr_t));
		break;
	}
	case ID_API_ISP_HSV_EX: {
		HSVAttrEX_t attr;

		ret = MI_ISP_GetHSV_EX(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(HSVAttrEX_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(HSVAttrEX_t));
		break;
	}
	case ID_API_ISP_Gamma: {
		GammaAttr_t attr;

		ret = MI_ISP_GetGamma(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(GammaAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(GammaAttr_t));
		break;
	}
	case ID_API_ISP_YUVGammaLut: {
		YUVGammaLutAttr_t attr;

		ret = MI_ISP_GetYUVGammaLut(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(YUVGammaLutAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(YUVGammaLutAttr_t));
		break;
	}
	case ID_API_ISP_Contrast: {
		ContrastAttr_t attr;

		ret = MI_ISP_GetContrast(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(ContrastAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(ContrastAttr_t));
		break;
	}
	case ID_API_ISP_Brightness: {
		BrightnessAttr_t attr;

		ret = MI_ISP_GetBrightness(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(BrightnessAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(BrightnessAttr_t));
		break;
	}
	case ID_API_ISP_Lightness: {
		LightnessAttr_t attr;

		ret = MI_ISP_GetLightness(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(LightnessAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(LightnessAttr_t));
		break;
	}
	case ID_API_ISP_Sharpness: {
		SharpnessAttr_t attr;

		ret = MI_ISP_GetSharpness(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(SharpnessAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(SharpnessAttr_t));
		break;
	}
	case ID_API_ISP_Sharpness_EX: {
		SharpnessAttrEX_t attr;

		ret = MI_ISP_GetSharpness_EX(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(SharpnessAttrEX_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(SharpnessAttrEX_t));
		break;
	}
	case ID_API_ISP_NR2DBayer: {
		NRBayerAttr_t attr;

		ret = MI_ISP_GetNR2DBayer(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(NRBayerAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(NRBayerAttr_t));
		break;
	}
	case ID_API_ISP_NRDeSpike: {
		NRDeSpikeAttr_t attr;

		ret = MI_ISP_GetNRDeSpike(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(NRDeSpikeAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(NRDeSpikeAttr_t));
		break;
	}
	case ID_API_ISP_NRLuma: {
		NRLumaAttr_t attr;

		ret = MI_ISP_GetNRLuma(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(NRLumaAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(NRLumaAttr_t));
		break;
	}
	case ID_API_ISP_NR3D: {
		NR3DAttr_t attr;

		ret = MI_ISP_GetNR3D(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(NR3DAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(NR3DAttr_t));
		break;
	}
	case ID_API_ISP_BDNRAttr: {
		BDNRAttr_t attr;

		ret = MI_ISP_GetNR3DBayer(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(BDNRAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(BDNRAttr_t));
		break;
	}
	case ID_API_ISP_Defog: {
		DefogAttr_t attr;

		ret = MI_ISP_GetDefog(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(DefogAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(DefogAttr_t));
		break;
	}
	case ID_API_ISP_DRC: {
		DRCAttr_t attr;

		ret = MI_ISP_GetDRC(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(DRCAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(DRCAttr_t));
		break;
	}
	case ID_API_ISP_WDR: {
		WdrAttr_t attr;

		ret = MI_ISP_GetWDR(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(WdrAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(WdrAttr_t));
		break;
	}
	case ID_API_ISP_LSC: {
		LscAttr_t attr;

		ret = MI_ISP_GetLSC(nChannel, &attr);
		paramNum = 1;
		*GetLen = 8 + sizeof(LscAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &attr, sizeof(LscAttr_t));
		break;
	}
	case ID_API_ISP_Exposure: {
		ExposureControlType_e type;

		ret = MI_ISP_GetExposure(nChannel, &type);
		paramNum = 1;
		*GetLen = 8 + sizeof(ExposureControlType_e);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &type, sizeof(ExposureControlType_e));
		break;
	}
	case ID_API_ISP_IQMode: {
		IQMode_e type;

		ret = MI_ISP_GetIQMode(nChannel, &type);
		paramNum = 1;
		*GetLen = 8 + sizeof(IQMode_e);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &type, sizeof(IQMode_e));
		break;
	}
	case ID_API_VENC_RcParamEx: {
		VencRcParamEx_t type;

		ret = MI_VENC_GetRcParamEx(0, &type);
		paramNum = 1;
		*GetLen = 8 + sizeof(VencRcParamEx_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &type, sizeof(VencRcParamEx_t));
		break;
	}
	case ID_API_VI_SensorFrameRate: {
		S32 rate;
		F32 sensorFps;

		ret = MI_VI_GetSensorFrameRate(&sensorFps);
		rate = (S32)sensorFps;
		paramNum = 1;
		*GetLen = 8 + sizeof(S32);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &rate, sizeof(S32));
		break;
	}
	case ID_API_VENC_Resolution: {
		Size_t size;

		ret = MI_VENC_GetResolution(0, &size);
		paramNum = 1;
		*GetLen = 8 + sizeof(Size_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &size, sizeof(Size_t));
		break;
	}
	case ID_API_ISP_FPN: {
		FpnAttr_t *attr = malloc(sizeof(FpnAttr_t));

		if (attr != NULL) {
			ret = MI_ISP_GetFPN(nChannel, attr);
			paramNum = 1;
			*GetLen = 8 + sizeof(FpnAttr_t);
			paramOffset[0] = 0;
			memcpy(GetBuf, &apiId, 2);
			memcpy(GetBuf + 2, &paramNum, 2);
			memcpy(GetBuf + 4, paramOffset, 4);
			memcpy(GetBuf + 8, attr, sizeof(FpnAttr_t));
			free(attr);
		} else {
			ret = -1;
			printf("[%s][%s] ID_API_ISP_FPN malloc param failed\n", __FILE__, __func__);
		}
		break;
	}
	case ID_API_PLUGIN_I2C_ACCESS:
	case ID_API_COMMON_I2C_ACCESS: {
		U16 apiId = *(U16 *)CmdBuf;
		U16 paramNum;
		U32 *paramOffset = (U32 *)(CmdBuf + 4);
		char *paramArray[IQ_PARAM_MAX] = {0};
		U32 SlaveAddr, AddrWidth, DataWidth, I2CSpeed, Addr;

		if (GetParams(CmdBuf, CmdLen, paramArray) != 0) {
			printf("[%s][%s] param error cmdlen=%d\n", __FILE__, __func__, CmdLen);
			ret = -1;
			break;
		}
		paramNum = *(U16 *)(CmdBuf + 2);
		if (NO_PARAM(0, sizeof(U32)) || NO_PARAM(1, sizeof(U32)) || NO_PARAM(2, sizeof(U32)) ||
			NO_PARAM(3, sizeof(U32)) || NO_PARAM(4, sizeof(U32)) || CmdLen != 4 + paramNum * sizeof(U32) + paramNum * sizeof(U32)) {
			ret = -1;
			printf("[%s][%s] ID_API_COMMON_I2C_ACCESS error param \n", __FILE__, __func__);
			break;
		} else {
			U32 Data;

			SlaveAddr = *(U32 *)paramArray[0];
			AddrWidth = *(U32 *)paramArray[1];
			DataWidth = *(U32 *)paramArray[2];
			I2CSpeed = *(U32 *)paramArray[3];
			Addr = *(U32 *)paramArray[4];
			ret = MI_ISP_ReadI2C(SlaveAddr, AddrWidth, DataWidth, I2CSpeed, Addr, &Data);
			paramNum = 1;
			*GetLen = 8 + sizeof(U32);
			paramOffset[0] = 0;
			memcpy(GetBuf, &apiId, 2);
			memcpy(GetBuf + 2, &paramNum, 2);
			memcpy(GetBuf + 4, paramOffset, 4);
			memcpy(GetBuf + 8, &Data, sizeof(U32));
		}
		break;
	}
	case ID_API_MAINTOOL_SensorInfo:
	case ID_API_COMMON_SENSOR_INFO: {
		SensorInfo_t type;

		ret = MI_ISP_QuerySensorInfo(nChannel, &type);
		paramNum = 1;
		*GetLen = 8 + sizeof(SensorInfo_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &type, sizeof(SensorInfo_t));
		break;
	}
	case ID_API_MAINTOOL_IQInd: {
		U8 iqInd;

		ret = MI_ISP_GetIQInd(nChannel, &iqInd);
		paramNum = 1;
		*GetLen = 8 + sizeof(U8);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &iqInd, sizeof(U8));
		break;
	}
	case ID_API_PLUGIN_OBCCALIB:
	case ID_API_COMMON_OBCCALIB: {
		OBC4Ch_t type;

		ret = MI_ISP_GetOBCCALIB(nChannel, &type);
		paramNum = 1;
		*GetLen = 8 + sizeof(OBC4Ch_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &type, sizeof(OBC4Ch_t));
		break;
	}
	case ID_API_PLUGIN_WBCT: {
		AWBCTCaliAttr_t type;

		ret = MI_ISP_GetWBCT(nChannel, &type);
		paramNum = 1;
		*GetLen = 8 + sizeof(AWBCTCaliAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &type, sizeof(AWBCTCaliAttr_t));
		break;
	}
	case ID_API_MAINTOOL_ByPass: {
		APIID_e apiID;
		BypassMode_e mode;

		if (CmdLen < 4 || CmdLen < (int)(4 + *(U16 *)(CmdBuf + 2) * 4 + sizeof(APIID_e))) {
			printf("[%s][%s] param error cmdlen=%d\n", __FILE__, __func__, CmdLen);
			return -1;
		}
		paramNum = *(U16 *)(CmdBuf + 2);
		apiID = *(APIID_e *)(CmdBuf + 4 + paramNum * 4);
		ret = MI_ISP_GetByPassMode(nChannel, apiID, &mode);
		paramNum = 1;
		*GetLen = 8 + sizeof(BypassMode_e);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &mode, sizeof(BypassMode_e));
		break;
	}
	case ID_API_PLUGIN_AWBCTStats: {
		AWBCTStats_t type;

		ret = MI_ISP_GetAWBCTStats(nChannel, &type);
		paramNum = 1;
		*GetLen = 8 + sizeof(AWBCTStats_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &type, sizeof(AWBCTStats_t));
		break;
	}
	case ID_API_PLUGIN_AWBHWStats: {
		AWBHWStats_t type;

		ret = MI_ISP_GetAWBHWStats(nChannel, &type);
		paramNum = 1;
		*GetLen = 8 + sizeof(AWBHWStats_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &type, sizeof(AWBHWStats_t));
		break;
	}
	case ID_API_CALIBRATION_CaliInfo: {
		CalibrationINFO cali_info = {0};
		CaliDBInfo calidb;

		ret = IQSERVER_read_calibration_db(&calidb);
		if (ret == 0) {
			if (access(calidb.ae_path, F_OK) == 0)
				cali_info.bAE = TRUE;
			if (access(calidb.awb_path, F_OK) == 0)
				cali_info.bAWB = TRUE;
			if (access(calidb.dpc_path, F_OK) == 0)
				cali_info.bDPC = TRUE;
			if (access(calidb.obc_path, F_OK) == 0)
				cali_info.bOBC = TRUE;
			if (access(calidb.mingain_path, F_OK) == 0)
				cali_info.bMINGAIN = TRUE;
			if (access(calidb.shutter_path, F_OK) == 0)
				cali_info.bSHUTTER = TRUE;
			if (access(calidb.gain_path, F_OK) == 0)
				cali_info.bGAIN = TRUE;
			if (access(calidb.alsc_path, F_OK) == 0)
				cali_info.bALSC = TRUE;
			if (access(calidb.fpn_path, F_OK) == 0)
				cali_info.bFPN = TRUE;
		}
		ret = 0;
		paramNum = 1;
		*GetLen = 8 + sizeof(CalibrationINFO);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &cali_info, sizeof(CalibrationINFO));
		break;
	}
	case ID_API_CALIBRATION_CaliData: {
		U16 apiId = *(U16 *)CmdBuf;
		U16 paramNum;
		U32 *paramOffset = (U32 *)(CmdBuf + 4);
		char *paramArray[IQ_PARAM_MAX] = {0};
		CaliItem cali_item;
		char *pData = NULL;
		S32 data_size = 0;

		if (GetParams(CmdBuf, CmdLen, paramArray) != 0) {
			printf("[%s][%s] param error cmdlen=%d\n", __FILE__, __func__, CmdLen);
			ret = -1;
			break;
		}
		paramNum = *(U16 *)(CmdBuf + 2);
		if (NO_PARAM(0, sizeof(CaliItem)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(CaliItem)) {
			printf("[%s][%s] ID_API_CALIBRATION_20_CaliData error param \n", __FILE__, __func__);
			ret = -1;
			break;
		}
		cali_item = *(CaliItem *)paramArray[0];
		if (cali_item == CALI_ITEN_AE)
			IQSERVER_load_calibration_data(&pData, &data_size, CALI_ITEN_AE);
		if (data_size > API_BUF_SIZE - 8) {
			free(pData);
			ret = -1;
			break;
		}
		paramNum = 1;
		*GetLen = 8 + data_size;
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, pData, data_size);
		printf("data_size=%d\n", data_size);
		free(pData);
		ret = 0;
		break;
	}
	case ID_API_CALIBRATION_CaliPath: {
		U16 apiId = *(U16 *)CmdBuf;
		U16 paramNum;
		U32 *paramOffset = (U32 *)(CmdBuf + 4);
		char *paramArray[IQ_PARAM_MAX] = {0};
		CaliDataPath cali_path;

		printf("CmdLen=%d\n", CmdLen);
		if (GetParams(CmdBuf, CmdLen, paramArray) != 0) {
			printf("[%s][%s] param error cmdlen=%d\n", __FILE__, __func__, CmdLen);
			ret = -1;
			break;
		}
		paramNum = *(U16 *)(CmdBuf + 2);
		if (NO_PARAM(0, sizeof(CaliDataPath)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(CaliDataPath)) {
			printf("[%s][%s] ID_API_CALIBRATION_20_CaliPath error param \n", __FILE__, __func__);
			ret = -1;
			break;
		}
		memcpy(&cali_path, paramArray[0], sizeof(CaliDataPath));
		cali_path.filepath[sizeof(cali_path.filepath) - 1] = '\0';
		printf("cali_path.item = %d\n", cali_path.item);
		ret = IQSERVER_get_cali_data_path(&cali_path);
		if (ret == 0) {
			printf("==> cali_path=%s\n", cali_path.filepath);
			paramNum = 1;
			*GetLen = 8 + sizeof(CaliDataPath);
			paramOffset[0] = 0;
			memcpy(GetBuf, &apiId, 2);
			memcpy(GetBuf + 2, &paramNum, 2);
			memcpy(GetBuf + 4, paramOffset, 4);
			memcpy(GetBuf + 8, &cali_path, sizeof(CaliDataPath));
		}
		break;
	}
	case ID_API_CALIBRATION_CaliDBPath: {
		CaliDBPath db_path;

		memset(&db_path, 0, sizeof(CaliDBPath));
		ret = IQSERVER_get_calibration_db_path(db_path.path);
		paramNum = 1;
		*GetLen = 8 + sizeof(CaliDBPath);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &db_path, sizeof(CaliDBPath));
		break;
	}
	case ID_API_COMMON_FILE_ID: {
		U32 file_id = 0;
		FILE *fp;
		char buffer[1024];
		size_t bytes_read;
		char *match;
		char name[32], chipname[32];

		fp = fopen("/proc/cpuinfo", "r");
		if (fp == NULL) {
			ret = -1;
			break;
		}
		bytes_read = fread(buffer, 1, sizeof(buffer), fp);
		fclose(fp);
		if (bytes_read == 0 || bytes_read == sizeof(buffer))
			return 0;
		buffer[bytes_read] = '\0';
		match = strstr(buffer, "Hardware");
		if (match == NULL || sscanf(match, "Hardware        : %31s %31s", name, chipname) != 2) {
			ret = -1;
			break;
		}
		printf("%s %s\n", name, chipname);
		if (strcmp("Infinity", chipname) == 0)
			file_id = FILE_ID_INFINITY;
		if (strcmp("Infinity3", chipname) == 0)
			file_id = FILE_ID_INFINITY3;
		ret = 0;
		paramNum = 1;
		*GetLen = 8 + sizeof(U32);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &file_id, sizeof(U32));
		break;
	}
	case ID_API_ISP_IQVersionInfo: {
		U16 Major, Minor;

		ret = MI_ISP_GetIQVersionInfo(nChannel, &Major, &Minor);
		paramNum = 2;
		paramOffset[0] = 0;
		paramOffset[1] = sizeof(U16);
		*GetLen = 4 + 2 * 4 + 2 * sizeof(U16);
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 8);
		memcpy(GetBuf + 12, &Major, sizeof(U16));
		memcpy(GetBuf + 12 + sizeof(U16), &Minor, sizeof(U16));
		break;
	}
	case ID_API_ISP_AFWindow: {
		AFWin_t type;

		ret = MI_ISP_GetAFWindow(nChannel, &type);
		paramNum = 1;
		*GetLen = 8 + sizeof(AFWin_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &type, sizeof(AFWin_t));
		break;
	}
	case ID_API_ISP_AFFilter: {
		AFFilterAttr_t type;

		ret = MI_ISP_GetAFFilter(nChannel, &type);
		paramNum = 1;
		*GetLen = 8 + sizeof(AFFilterAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &type, sizeof(AFFilterAttr_t));
		break;
	}
	case ID_API_ISP_QueryAFInfo: {
		AFInfo_t type;

		ret = MI_ISP_QueryAFInfo(nChannel, &type);
		paramNum = 1;
		*GetLen = 8 + sizeof(AFInfo_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &type, sizeof(AFInfo_t));
		break;
	}
	case ID_API_ISP_HDR16to12: {
		Hdr16to12Attr_t type;

		ret = MI_ISP_GetHDR16to12(nChannel, &type);
		paramNum = 1;
		*GetLen = 8 + sizeof(Hdr16to12Attr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &type, sizeof(Hdr16to12Attr_t));
		break;
	}
	case ID_API_ISP_ColorTransform: {
		ColortransAttr_t type;

		ret = MI_ISP_GetColorTrans(nChannel, &type);
		paramNum = 1;
		*GetLen = 8 + sizeof(ColortransAttr_t);
		paramOffset[0] = 0;
		memcpy(GetBuf, &apiId, 2);
		memcpy(GetBuf + 2, &paramNum, 2);
		memcpy(GetBuf + 4, paramOffset, 4);
		memcpy(GetBuf + 8, &type, sizeof(ColortransAttr_t));
		break;
	}
	default:
		ret = -1;
		break;
	}

	if (ret != 0) {
		printf("[%s][%s] ret=%d \n", __FILE__, __func__, ret);
		*ResCode = IQ_RES_ERROR;
		ret = -1;
	} else {
		*ResCode = IQ_RES_OK;
	}
	printf("[%s][%s] end \n", __FILE__, __func__);
	return ret;
}

int SetApi(char *CmdBuf, int CmdLen, IQ_RESPONSE_CODE_E *ResCode)
{
	int ret = -1;

	printf("[%s][%s] start \n", __FILE__, __func__);
	if (CmdBuf == NULL || ResCode == NULL || CmdLen < 4) {
		printf("[%s][%s] param error cmdlen=%d\n", __FILE__, __func__, CmdLen);
		return -1;
	}

	U16 apiId = *(U16 *)CmdBuf;
	U16 paramNum = *(U16 *)(CmdBuf + 2);
	char *paramArray[IQ_PARAM_MAX] = {0};
	U32 channel = 0;

	if (GetParams(CmdBuf, CmdLen, paramArray) != 0) {
		printf("[%s][%s] param error cmdlen=%d\n", __FILE__, __func__, CmdLen);
		*ResCode = IQ_RES_ERROR;
		return -1;
	}
	printf("Set apiid=%d\n", apiId);

	switch (apiId) {
	case ID_API_ISP_ExposureAttr:
		if (NO_PARAM(0, sizeof(ExpoAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(ExpoAttr_t)) {
			printf("[%s][%s] ID_API_ISP_ExposureAttr error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			ExpoAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(ExpoAttr_t));
			ret = MI_ISP_SetExposureAttr(channel, attr);
		}
		break;
	case ID_API_ISP_ExposureStgyProp:
		if (NO_PARAM(0, sizeof(U32)) || NO_PARAM(1, sizeof(U32)) || CmdLen != 4 + paramNum * sizeof(U32) + 2 * sizeof(U32)) {
			printf("[%s][%s] ID_API_ISP_ExposureStgyProp error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			U32 Strength, Sensitivity;

			memcpy(&Strength, paramArray[0], sizeof(U32));
			memcpy(&Sensitivity, paramArray[1], sizeof(U32));
			ret = MI_ISP_SetExposureStgyProp(channel, Strength, Sensitivity);
		}
		break;
	case ID_API_ISP_RGBIRExposureAttr:
		if (NO_PARAM(0, sizeof(RGBIRExpoAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(RGBIRExpoAttr_t)) {
			printf("[%s][%s] ID_API_ISP_ExposureAttr error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			RGBIRExpoAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(RGBIRExpoAttr_t));
			ret = MI_ISP_SetRGBIRExposureAttr(channel, attr);
		}
		break;
	case ID_API_ISP_WhiteBalanceAttr:
		if (NO_PARAM(0, sizeof(WBAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(WBAttr_t)) {
			printf("[%s][%s] ID_API_ISP_WhiteBalanceAttr error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			WBAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(WBAttr_t));
			ret = MI_ISP_SetWhiteBalanceAttr(channel, attr);
		}
		break;
	case ID_API_ISP_WhiteBalanceAttrEX:
		if (NO_PARAM(0, sizeof(WBAttrEX_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(WBAttrEX_t)) {
			printf("[%s][%s] ID_API_ISP_WhiteBalanceAttrEX error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			WBAttrEX_t attr;

			memcpy(&attr, paramArray[0], sizeof(WBAttrEX_t));
			ret = MI_ISP_SetWhiteBalanceAttrEX(channel, attr);
		}
		break;
	case ID_API_ISP_BlackLevel:
		if (NO_PARAM(0, sizeof(OBCAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(OBCAttr_t)) {
			printf("[%s][%s] ID_API_ISP_BlackLevel error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			OBCAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(OBCAttr_t));
			ret = MI_ISP_SetBlackLevel(channel, attr);
		}
		break;
	case ID_API_ISP_DP:
		if (NO_PARAM(0, sizeof(DynamicDPAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(DynamicDPAttr_t)) {
			printf("[%s][%s] ID_API_ISP_DP error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			DynamicDPAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(DynamicDPAttr_t));
			ret = MI_ISP_SetDP(channel, attr);
		}
		break;
	case ID_API_ISP_Crosstalk:
		if (NO_PARAM(0, sizeof(CrosstalkAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(CrosstalkAttr_t)) {
			printf("[%s][%s] ID_API_ISP_Crosstalk error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			CrosstalkAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(CrosstalkAttr_t));
			ret = MI_ISP_SetCrosstalk(channel, attr);
		}
		break;
	case ID_API_ISP_AntiFalseColor:
		if (NO_PARAM(0, sizeof(FalseColorAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(FalseColorAttr_t)) {
			printf("[%s][%s] ID_API_ISP_AntiFalseColor error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			FalseColorAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(FalseColorAttr_t));
			ret = MI_ISP_SetAntiFalseColor(channel, attr);
		}
		break;
	case ID_API_ISP_AntiFalseColor_EX:
		if (NO_PARAM(0, sizeof(FalseColorAttrEX_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(FalseColorAttrEX_t)) {
			printf("[%s][%s] ID_API_ISP_AntiFalseColor_EX error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			FalseColorAttrEX_t attr;

			memcpy(&attr, paramArray[0], sizeof(FalseColorAttrEX_t));
			ret = MI_ISP_SetAntiFalseColor_EX(channel, attr);
		}
		break;
	case ID_API_ISP_RGBIR:
		if (NO_PARAM(0, sizeof(RGBIRAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(RGBIRAttr_t)) {
			printf("[%s][%s] ID_API_ISP_RGBIR error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			RGBIRAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(RGBIRAttr_t));
			ret = MI_ISP_SetRGBIR(channel, attr);
		}
		break;
	case ID_API_ISP_CCM:
		if (NO_PARAM(0, sizeof(RGBMatrixAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(RGBMatrixAttr_t)) {
			printf("[%s][%s] ID_API_ISP_CCM error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			RGBMatrixAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(RGBMatrixAttr_t));
			ret = MI_ISP_SetCCM(channel, attr);
		}
		break;
	case ID_API_ISP_CCM_EX:
		if (NO_PARAM(0, sizeof(RGBMatrixAttrEX_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(RGBMatrixAttrEX_t)) {
			printf("[%s][%s] ID_API_ISP_CCM_EX error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			RGBMatrixAttrEX_t attr;

			memcpy(&attr, paramArray[0], sizeof(RGBMatrixAttrEX_t));
			ret = MI_ISP_SetCCM_EX(channel, attr);
		}
		break;
	case ID_API_ISP_Saturation:
		if (NO_PARAM(0, sizeof(SaturationAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(SaturationAttr_t)) {
			printf("[%s][%s] ID_API_ISP_Saturation error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			SaturationAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(SaturationAttr_t));
			ret = MI_ISP_SetSaturation(channel, attr);
		}
		break;
	case ID_API_ISP_ColorToGray:
		if (NO_PARAM(0, sizeof(ColorToGrayAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(ColorToGrayAttr_t)) {
			printf("[%s][%s] ID_API_ISP_ColorToGray error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			ColorToGrayAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(ColorToGrayAttr_t));
			ret = MI_ISP_SetColorToGray(channel, attr);
		}
		break;
	case ID_API_ISP_ACM:
		if (NO_PARAM(0, sizeof(ACMAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(ACMAttr_t)) {
			printf("[%s][%s] ID_API_ISP_ACM error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			ACMAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(ACMAttr_t));
			ret = MI_ISP_SetACM(channel, attr);
		}
		break;
	case ID_API_ISP_HSV:
		if (NO_PARAM(0, sizeof(HSVAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(HSVAttr_t)) {
			printf("[%s][%s] ID_API_ISP_HSV error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			HSVAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(HSVAttr_t));
			ret = MI_ISP_SetHSV(channel, attr);
		}
		break;
	case ID_API_ISP_HSV_EX:
		if (NO_PARAM(0, sizeof(HSVAttrEX_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(HSVAttrEX_t)) {
			printf("[%s][%s] ID_API_ISP_HSV_EX error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			HSVAttrEX_t attr;

			memcpy(&attr, paramArray[0], sizeof(HSVAttrEX_t));
			ret = MI_ISP_SetHSV_EX(channel, attr);
		}
		break;
	case ID_API_ISP_Gamma:
		if (NO_PARAM(0, sizeof(GammaAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(GammaAttr_t)) {
			printf("[%s][%s] ID_API_ISP_Gamma error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			GammaAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(GammaAttr_t));
			ret = MI_ISP_SetGamma(channel, attr);
		}
		break;
	case ID_API_ISP_YUVGammaLut:
		if (NO_PARAM(0, sizeof(YUVGammaLutAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(YUVGammaLutAttr_t)) {
			printf("[%s][%s] ID_API_ISP_YUVGammaLut error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			YUVGammaLutAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(YUVGammaLutAttr_t));
			ret = MI_ISP_SetYUVGammaLut(channel, attr);
		}
		break;
	case ID_API_ISP_Contrast:
		if (NO_PARAM(0, sizeof(ContrastAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(ContrastAttr_t)) {
			printf("[%s][%s] ID_API_ISP_Contrast error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			ContrastAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(ContrastAttr_t));
			ret = MI_ISP_SetContrast(channel, attr);
		}
		break;
	case ID_API_ISP_Brightness:
		if (NO_PARAM(0, sizeof(BrightnessAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(BrightnessAttr_t)) {
			printf("[%s][%s] ID_API_ISP_Brightness error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			BrightnessAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(BrightnessAttr_t));
			ret = MI_ISP_SetBrightness(channel, attr);
		}
		break;
	case ID_API_ISP_Lightness:
		if (NO_PARAM(0, sizeof(LightnessAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(LightnessAttr_t)) {
			printf("[%s][%s] ID_API_ISP_Lightness error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			LightnessAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(LightnessAttr_t));
			ret = MI_ISP_SetLightness(channel, attr);
		}
		break;
	case ID_API_ISP_Sharpness:
		if (NO_PARAM(0, sizeof(SharpnessAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(SharpnessAttr_t)) {
			printf("[%s][%s] ID_API_ISP_Sharpness error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			SharpnessAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(SharpnessAttr_t));
			ret = MI_ISP_SetSharpness(channel, attr);
		}
		break;
	case ID_API_ISP_Sharpness_EX:
		if (NO_PARAM(0, sizeof(SharpnessAttrEX_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(SharpnessAttrEX_t)) {
			printf("[%s][%s] ID_API_ISP_Sharpness_EX error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			SharpnessAttrEX_t attr;

			memcpy(&attr, paramArray[0], sizeof(SharpnessAttrEX_t));
			ret = MI_ISP_SetSharpness_EX(channel, attr);
		}
		break;
	case ID_API_ISP_NR2DBayer:
		if (NO_PARAM(0, sizeof(NRBayerAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(NRBayerAttr_t)) {
			printf("[%s][%s] ID_API_ISP_NR2DBayer error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			NRBayerAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(NRBayerAttr_t));
			ret = MI_ISP_SetNR2DBayer(channel, attr);
		}
		break;
	case ID_API_ISP_NRDeSpike:
		if (NO_PARAM(0, sizeof(NRDeSpikeAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(NRDeSpikeAttr_t)) {
			printf("[%s][%s] ID_API_ISP_NRDeSpike error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			NRDeSpikeAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(NRDeSpikeAttr_t));
			ret = MI_ISP_SetNRDeSpike(channel, attr);
		}
		break;
	case ID_API_ISP_NRLuma:
		if (NO_PARAM(0, sizeof(NRLumaAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(NRLumaAttr_t)) {
			printf("[%s][%s] ID_API_ISP_NRLuma error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			NRLumaAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(NRLumaAttr_t));
			ret = MI_ISP_SetNRLuma(channel, attr);
		}
		break;
	case ID_API_ISP_NR3D:
		if (NO_PARAM(0, sizeof(NR3DAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(NR3DAttr_t)) {
			printf("[%s][%s] ID_API_ISP_NR3D error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			NR3DAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(NR3DAttr_t));
			ret = MI_ISP_SetNR3D(channel, attr);
		}
		break;
	case ID_API_ISP_BDNRAttr:
		if (NO_PARAM(0, sizeof(BDNRAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(BDNRAttr_t)) {
			printf("[%s][%s] ID_API_ISP_BDNRAttr error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			BDNRAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(BDNRAttr_t));
			ret = MI_ISP_SetNR3DBayer(channel, attr);
		}
		break;
	case ID_API_ISP_Defog:
		if (NO_PARAM(0, sizeof(DefogAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(DefogAttr_t)) {
			printf("[%s][%s] ID_API_ISP_Defog error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			DefogAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(DefogAttr_t));
			ret = MI_ISP_SetDefog(channel, attr);
		}
		break;
	case ID_API_ISP_DRC:
		if (NO_PARAM(0, sizeof(DRCAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(DRCAttr_t)) {
			printf("[%s][%s] ID_API_ISP_DRC error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			DRCAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(DRCAttr_t));
			ret = MI_ISP_SetDRC(channel, attr);
		}
		break;
	case ID_API_ISP_WDR:
		if (NO_PARAM(0, sizeof(WdrAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(WdrAttr_t)) {
			printf("[%s][%s] ID_API_ISP_WDR error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			WdrAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(WdrAttr_t));
			ret = MI_ISP_SetWDR(channel, attr);
		}
		break;
	case ID_API_ISP_LSC:
		if (NO_PARAM(0, sizeof(LscAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(LscAttr_t)) {
			printf("[%s][%s] ID_API_ISP_LSC error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			LscAttr_t attr;

			memcpy(&attr, paramArray[0], sizeof(LscAttr_t));
			ret = MI_ISP_SetLSC(channel, attr);
		}
		break;
	case ID_API_ISP_Exposure:
		if (NO_PARAM(0, sizeof(ExposureControlType_e)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(ExposureControlType_e)) {
			printf("[%s][%s] ID_API_ISP_Exposure error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			ExposureControlType_e type;

			memcpy(&type, paramArray[0], sizeof(ExposureControlType_e));
			ret = MI_ISP_SetExposure(channel, type);
		}
		break;
	case ID_API_ISP_IQMode:
		if (NO_PARAM(0, sizeof(IQMode_e)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(IQMode_e)) {
			printf("[%s][%s] ID_API_ISP_IQMode error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			IQMode_e type;

			memcpy(&type, paramArray[0], sizeof(IQMode_e));
			ret = MI_ISP_SetIQMode(channel, type);
		}
		break;
	case ID_API_VENC_RcParamEx:
		if (NO_PARAM(0, sizeof(VencRcParamEx_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(VencRcParamEx_t)) {
			printf("[%s][%s] ID_API_VENC_RcParamEx error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			VencRcParamEx_t type;

			memcpy(&type, paramArray[0], sizeof(VencRcParamEx_t));
			ret = MI_VENC_SetRcParamEx(0, &type);
		}
		break;
	case ID_API_VI_SensorFrameRate:
		if (NO_PARAM(0, sizeof(S32)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(S32)) {
			printf("[%s][%s] ID_API_VI_SensorFrameRate error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			S32 rate;
			VencFramerate_t frameRate;

			memcpy(&rate, paramArray[0], sizeof(S32));
			MI_VENC_GetFrameRate(0, &frameRate);
			ret = MI_VI_SetSensorFrameRate((F32)rate);
			frameRate.dstFrmRate = rate;
			MI_VENC_SetFrameRate(0, &frameRate);
		}
		break;
	case ID_API_VENC_Resolution:
		if (NO_PARAM(0, sizeof(Size_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(Size_t)) {
			printf("[%s][%s] ID_API_VENC_Resolution error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			Size_t size, size_pred;

			memcpy(&size, paramArray[0], sizeof(Size_t));
			ret = MI_VENC_GetResolution(0, &size_pred);
			if (size_pred.width != size.width || size_pred.height != size.height) {
				ret = MI_VENC_SetResolution(0, &size);
				if (ret == 0) {
					g_width = size.width;
					g_height = size.height;
				}
			} else {
				printf("[%s][%s] already set the same resolution \n", __FILE__, __func__);
			}
		}
		break;
	case ID_API_ISP_FPN:
		if (NO_PARAM(0, sizeof(FpnAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(FpnAttr_t)) {
			printf("[%s][%s] ID_API_ISP_FPN error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			FpnAttr_t *attr;

			attr = malloc(sizeof(FpnAttr_t));
			if (attr != NULL) {
				memcpy(attr, paramArray[0], sizeof(FpnAttr_t));
				ret = MI_ISP_SetFPN(channel, *attr);
				free(attr);
			} else {
				ret = -1;
				printf("[%s][%s] ID_API_ISP_FPN malloc param failed\n", __FILE__, __func__);
			}
		}
		break;
	case ID_API_PLUGIN_I2C_ACCESS:
	case ID_API_COMMON_I2C_ACCESS:
		if (NO_PARAM(0, sizeof(U32)) || NO_PARAM(1, sizeof(U32)) || NO_PARAM(2, sizeof(U32)) || NO_PARAM(3, sizeof(U32)) ||
			NO_PARAM(4, sizeof(U32)) || NO_PARAM(5, sizeof(U32)) || CmdLen != 4 + paramNum * sizeof(U32) + 6 * sizeof(U32)) {
			printf("[%s][%s] ID_API_COMMON_I2C_ACCESS error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			U32 SlaveAddr, AddrWidth, DataWidth, I2CSpeed, Addr, Data;

			memcpy(&SlaveAddr, paramArray[0], sizeof(U32));
			memcpy(&AddrWidth, paramArray[1], sizeof(U32));
			memcpy(&DataWidth, paramArray[2], sizeof(U32));
			memcpy(&I2CSpeed, paramArray[3], sizeof(U32));
			memcpy(&Addr, paramArray[4], sizeof(U32));
			memcpy(&Data, paramArray[5], sizeof(U32));
			ret = MI_ISP_WriteI2C(SlaveAddr, AddrWidth, DataWidth, I2CSpeed, Addr, Data);
		}
		break;
	case ID_API_PLUGIN_WBCT:
		if (NO_PARAM(0, sizeof(AWBCTCaliAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(AWBCTCaliAttr_t)) {
			printf("[%s][%s] ID_API_PLUGIN_WBCT error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			AWBCTCaliAttr_t type;

			memcpy(&type, paramArray[0], sizeof(AWBCTCaliAttr_t));
			ret = MI_ISP_SetWBCT(channel, type);
		}
		break;
	case ID_API_MAINTOOL_ByPass:
		if (NO_PARAM(0, sizeof(APIID_e)) || NO_PARAM(1, sizeof(BypassMode_e)) ||
			CmdLen != 4 + paramNum * sizeof(U32) + sizeof(APIID_e) + sizeof(BypassMode_e)) {
			printf("[%s][%s] ID_API_MAINTOOL_ByPass error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			APIID_e apiID;
			BypassMode_e mode;

			memcpy(&apiID, paramArray[0], sizeof(APIID_e));
			memcpy(&mode, paramArray[1], sizeof(BypassMode_e));
			ret = MI_ISP_SetByPassMode(channel, apiID, mode);
		}
		break;
	case ID_API_CALIBRATION_CaliPath:
		printf("\n\n ID_API_CALIBRATION_20_CaliPath\n\n");
		if (NO_PARAM(0, sizeof(CaliDataPath)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(CaliDataPath)) {
			printf("[%s][%s] ID_API_CALIBRATION_20_CaliPath error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			CaliDataPath data_path;

			memcpy(&data_path, paramArray[0], sizeof(CaliDataPath));
			data_path.filepath[sizeof(data_path.filepath) - 1] = '\0';
			printf("filepath = %s \n", data_path.filepath);
			ret = IQSERVER_write_calibration_db(data_path);
		}
		break;
	case ID_API_CALIBRATION_CaliBVAV:
		if (NO_PARAM(0, sizeof(AeCaliCtrl_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(AeCaliCtrl_t)) {
			printf("[%s][%s] ID_API_CALIBRATION_20_CaliBVAV error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			AeCaliCtrl_t ae_Ctrl;
			S32 data_size;
			char *pData = NULL;
			CaliDataPath cali_data;
			CaliDBInfo cali_db;

			memcpy(&ae_Ctrl, paramArray[0], sizeof(AeCaliCtrl_t));
			ret = MI_ISP_CaliBVAVDataSize(channel, &data_size);
			if (ret != 0) {
				ret = -1;
				break;
			}
			pData = malloc(data_size);
			if (pData == NULL) {
				ret = -1;
				break;
			}
			ret = MI_ISP_CaliBVAV(channel, &ae_Ctrl, pData);
			if (ret == 0) {
				printf("calibration succ\n\n");
				printf("ae_Ctrl.Ret=%d \n\n", ae_Ctrl.Ret);
				cali_data.item = CALI_ITEN_AE;
				ret = IQSERVER_read_calibration_db(&cali_db);
				if (ret == 0) {
					strcpy(cali_data.filepath, cali_db.ae_path);
					ret = IQSERVER_save_calibration_data(pData, data_size, cali_data);
					if (ret == 0)
						ret = ae_Ctrl.Ret;
				}
			}
			if (pData != NULL)
				free(pData);
		}
		break;
	case ID_API_CALIBRATION_CaliALSC:
		if (NO_PARAM(0, sizeof(AlscCaliCtrl_t)) || NO_PARAM(1, sizeof(BOOL)) ||
			CmdLen != 4 + paramNum * sizeof(U32) + sizeof(AlscCaliCtrl_t) + sizeof(BOOL)) {
			printf("[%s][%s] SET_API_ID_CALIBRATION_CaliALSC error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			BOOL b_input_cali_data;
			AlscCaliCtrl_t alsc_Ctrl;
			S32 data_size;
			char *pData = NULL;
			CaliDataPath cali_data;
			CaliDBInfo cali_db;
			CaliItem cali_item = CALI_ITEN_ALSC;

			memcpy(&alsc_Ctrl, paramArray[0], sizeof(AlscCaliCtrl_t));
			memcpy(&b_input_cali_data, paramArray[1], sizeof(BOOL));
			if (b_input_cali_data) {
				printf("input cali data \n\n");
				ret = load_whole_calibration_data(&pData, &data_size, cali_item);
				if (ret == 0)
					ret = MI_ISP_CaliALSC(channel, &alsc_Ctrl, pData);
			} else {
				ret = MI_ISP_CaliALSCDataSize(channel, &data_size);
				if (ret == 0) {
					pData = malloc(data_size);
					if (pData == NULL) {
						ret = -1;
						break;
					}
					memset(pData, 0, data_size);
					ret = MI_ISP_CaliALSC(channel, &alsc_Ctrl, pData);
				} else {
					ret = -1;
				}
			}
			if (ret == 0) {
				printf("calibration succ\n\n");
				printf("alsc_Ctrl.Ret=%d \n\n", alsc_Ctrl.eRet);
				cali_data.item = CALI_ITEN_ALSC;
				ret = IQSERVER_read_calibration_db(&cali_db);
				if (ret == 0) {
					strcpy(cali_data.filepath, cali_db.alsc_path);
					ret = IQSERVER_save_calibration_data(pData, data_size, cali_data);
					if (ret == 0)
						ret = alsc_Ctrl.eRet;
				}
			}
			if (pData != NULL)
				free(pData);
		}
		break;
	case ID_API_CALIBRATION_CaliDPC:
		if (NO_PARAM(0, sizeof(DpcCaliCtrl_t)) || NO_PARAM(1, sizeof(BOOL)) ||
			CmdLen != 4 + paramNum * sizeof(U32) + sizeof(DpcCaliCtrl_t) + sizeof(BOOL)) {
			printf("[%s][%s] SET_API_ID_CALIBRATION_CaliDPC error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			BOOL b_input_cali_data;
			DpcCaliCtrl_t dpc_Ctrl;
			S32 data_size;
			char *pData = NULL;
			CaliDataPath cali_data;
			CaliDBInfo cali_db;
			CaliItem cali_item = CALI_ITEN_DPC;

			memcpy(&dpc_Ctrl, paramArray[0], sizeof(DpcCaliCtrl_t));
			memcpy(&b_input_cali_data, paramArray[1], sizeof(BOOL));
			if (b_input_cali_data) {
				printf("input cali data \n\n");
				ret = load_whole_calibration_data(&pData, &data_size, cali_item);
				if (ret == 0)
					ret = MI_ISP_CaliSDC(channel, &dpc_Ctrl, pData);
			} else {
				ret = MI_ISP_CaliSDCDataSize(channel, &data_size);
				if (ret == 0) {
					pData = malloc(data_size);
					if (pData == NULL) {
						ret = -1;
						break;
					}
					memset(pData, 0, data_size);
					ret = MI_ISP_CaliSDC(channel, &dpc_Ctrl, pData);
				} else {
					ret = -1;
				}
			}
			if (ret == 0) {
				printf("calibration succ\n\n");
				printf("dpc_Ctrl.Ret=%d \n\n", dpc_Ctrl.Ret);
				cali_data.item = CALI_ITEN_DPC;
				ret = IQSERVER_read_calibration_db(&cali_db);
				if (ret == 0) {
					strcpy(cali_data.filepath, cali_db.dpc_path);
					ret = IQSERVER_save_calibration_data(pData, data_size, cali_data);
					if (ret == 0)
						ret = dpc_Ctrl.Ret;
				}
			}
			if (pData != NULL)
				free(pData);
		}
		break;
	case ID_API_CALIBRATION_CaliGainLinearity:
		if (NO_PARAM(0, sizeof(GainLinearityCaliCtrl_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(GainLinearityCaliCtrl_t)) {
			printf("[%s][%s] SET_API_ID_CALIBRATION_CaliGainLinearity error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			GainLinearityCaliCtrl_t gainlinearity_Ctrl;
			S32 data_size;
			char *pData = NULL;
			CaliDataPath cali_data;
			CaliDBInfo cali_db;

			memcpy(&gainlinearity_Ctrl, paramArray[0], sizeof(GainLinearityCaliCtrl_t));
			ret = MI_ISP_CaliGainLinearityDataSize(channel, &data_size);
			if (ret != 0) {
				ret = -1;
				break;
			}
			pData = malloc(data_size);
			if (pData == NULL) {
				ret = -1;
				break;
			}
			memset(pData, 0, data_size);
			ret = MI_ISP_CaliGainLinearity(channel, &gainlinearity_Ctrl, pData);
			if (ret == 0) {
				printf("calibration succ\n\n");
				cali_data.item = CALI_ITEN_GAINLINEARITY;
				ret = IQSERVER_read_calibration_db(&cali_db);
				if (ret == 0) {
					strcpy(cali_data.filepath, cali_db.gain_path);
					ret = IQSERVER_save_calibration_data(pData, data_size, cali_data);
				}
			}
			if (pData != NULL)
				free(pData);
		}
		break;
	case ID_API_CALIBRATION_CaliShutterLinearity:
		if (NO_PARAM(0, sizeof(ShutterLinearityCaliCtrl_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(ShutterLinearityCaliCtrl_t)) {
			printf("[%s][%s] SET_API_ID_CALIBRATION_CaliShutterLinearity error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			ShutterLinearityCaliCtrl_t shutterlinearity_Ctrl;
			S32 data_size;
			char *pData = NULL;
			CaliDataPath cali_data;
			CaliDBInfo cali_db;

			memcpy(&shutterlinearity_Ctrl, paramArray[0], sizeof(ShutterLinearityCaliCtrl_t));
			ret = MI_ISP_CaliShutterLinearityDataSize(channel, &data_size);
			if (ret != 0) {
				ret = -1;
				break;
			}
			pData = malloc(data_size);
			if (pData == NULL) {
				ret = -1;
				break;
			}
			memset(pData, 0, data_size);
			ret = MI_ISP_CaliShutterLinearity(channel, &shutterlinearity_Ctrl, pData);
			if (ret == 0) {
				printf("calibration succ\n\n");
				cali_data.item = CALI_ITEN_SHUTTERLINEARITY;
				ret = IQSERVER_read_calibration_db(&cali_db);
				if (ret == 0) {
					strcpy(cali_data.filepath, cali_db.shutter_path);
					ret = IQSERVER_save_calibration_data(pData, data_size, cali_data);
				}
			}
			if (pData != NULL)
				free(pData);
		}
		break;
	case ID_API_CALIBRATION_CaliMinGain:
		if (NO_PARAM(0, sizeof(MinGainCaliCtrl_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(MinGainCaliCtrl_t)) {
			printf("[%s][%s] SET_API_ID_CALIBRATION_CaliMinGain error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			MinGainCaliCtrl_t mingain_Ctrl;
			S32 data_size;
			char *pData = NULL;
			CaliDataPath cali_data;
			CaliDBInfo cali_db;

			memcpy(&mingain_Ctrl, paramArray[0], sizeof(MinGainCaliCtrl_t));
			ret = MI_ISP_CaliMinGainDataSize(channel, &data_size);
			if (ret != 0) {
				ret = -1;
				break;
			}
			pData = malloc(data_size);
			if (pData == NULL) {
				ret = -1;
				break;
			}
			memset(pData, 0, data_size);
			ret = MI_ISP_CaliMinGain(channel, &mingain_Ctrl, pData);
			if (ret == 0) {
				printf("calibration succ\n\n");
				cali_data.item = CALI_ITEN_MINGAIN;
				ret = IQSERVER_read_calibration_db(&cali_db);
				if (ret == 0) {
					strcpy(cali_data.filepath, cali_db.mingain_path);
					ret = IQSERVER_save_calibration_data(pData, data_size, cali_data);
				}
			}
			if (pData != NULL)
				free(pData);
		}
		break;
	case ID_API_CALIBRATION_CaliOB:
		if (NO_PARAM(0, sizeof(ObCaliCtrl_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(ObCaliCtrl_t)) {
			printf("[%s][%s] SET_API_ID_CALIBRATION_CaliOB error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			ObCaliCtrl_t ob_Ctrl;
			S32 data_size;
			char *pData = NULL;
			CaliDataPath cali_data;
			CaliDBInfo cali_db;

			memcpy(&ob_Ctrl, paramArray[0], sizeof(ObCaliCtrl_t));
			ret = MI_ISP_CaliOBDataSize(channel, &data_size);
			if (ret != 0) {
				ret = -1;
				break;
			}
			pData = malloc(data_size);
			if (pData == NULL) {
				ret = -1;
				break;
			}
			memset(pData, 0, data_size);
			ret = MI_ISP_CaliOB(channel, &ob_Ctrl, pData);
			if (ret == 0) {
				printf("calibration succ\n\n");
				printf("ob_Ctrl.Ret=%d \n\n", ob_Ctrl.eRet);
				cali_data.item = CALI_ITEN_OBC;
				ret = IQSERVER_read_calibration_db(&cali_db);
				if (ret == 0) {
					strcpy(cali_data.filepath, cali_db.obc_path);
					ret = IQSERVER_save_calibration_data(pData, data_size, cali_data);
					if (ret == 0)
						ret = ob_Ctrl.eRet;
				}
			}
			if (pData != NULL)
				free(pData);
		}
		break;
	case ID_API_CALIBRATION_CaliAWB:
		if (NO_PARAM(0, sizeof(AwbCaliCtrl_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(AwbCaliCtrl_t)) {
			printf("[%s][%s] SET_API_ID_CALIBRATION_CaliAWB error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			AwbCaliCtrl_t awb_Ctrl;
			S32 cali_data_size = 0;
			char *pData = NULL;
			CaliDataPath cali_data;
			CaliDBInfo cali_db;

			memcpy(&awb_Ctrl, paramArray[0], sizeof(AwbCaliCtrl_t));
			ret = MI_ISP_CaliAWBDataSize(channel, &cali_data_size);
			if (ret != 0) {
				ret = -1;
				break;
			}
			printf("calibration succ\n\n");
			printf("awb_Ctrl.Ret=%d \n\n", awb_Ctrl.Ret);
			cali_data.item = CALI_ITEN_AWB;
			ret = IQSERVER_read_calibration_db(&cali_db);
			if (ret == 0) {
				S32 cur_data_size = cali_data_size;

				strcpy(cali_data.filepath, cali_db.awb_path);
				ret = IQSERVER_load_calibration_data(&pData, &cur_data_size, CALI_ITEN_AWB);
				if (ret < 0 || cur_data_size != cali_data_size) {
					free(pData);
					pData = NULL;
				}
			}
			if (pData == NULL) {
				pData = calloc(1, cali_data_size);
				if (pData == NULL) {
					ret = -1;
					break;
				}
			}
			ret = MI_ISP_CaliAWB(channel, &awb_Ctrl, pData);
			if (ret == 0) {
				printf("calibration succ\n\n");
				printf("awb_Ctrl.Ret=%d \n\n", awb_Ctrl.Ret);
				ret = IQSERVER_read_calibration_db(&cali_db);
				if (ret == 0) {
					strcpy(cali_data.filepath, cali_db.awb_path);
					ret = IQSERVER_save_calibration_data(pData, cali_data_size, cali_data);
					if (ret == 0)
						ret = awb_Ctrl.Ret;
				}
			}
			if (pData != NULL)
				free(pData);
		}
		break;
	case ID_API_CALIBRATION_CaliFPN:
		if (NO_PARAM(0, sizeof(FpnCaliCtrl_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(FpnCaliCtrl_t)) {
			printf("[%s][%s] SET_API_ID_CALIBRATION_CaliFPN error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			FpnCaliCtrl_t fpn_Ctrl;
			S32 data_size;
			char *pData = NULL;
			CaliDataPath cali_data;
			CaliDBInfo cali_db;

			memcpy(&fpn_Ctrl, paramArray[0], sizeof(FpnCaliCtrl_t));
			ret = MI_ISP_CaliFPNDataSize(channel, &data_size);
			if (ret != 0) {
				ret = -1;
				break;
			}
			pData = malloc(data_size);
			if (pData == NULL) {
				ret = -1;
				break;
			}
			memset(pData, 0, data_size);
			ret = MI_ISP_CaliFPN(channel, &fpn_Ctrl, pData);
			if (ret == 0) {
				printf("calibration succ\n\n");
				cali_data.item = CALI_ITEN_FPN;
				ret = IQSERVER_read_calibration_db(&cali_db);
				if (ret == 0) {
					strcpy(cali_data.filepath, cali_db.fpn_path);
					ret = IQSERVER_save_calibration_data(pData, data_size, cali_data);
				}
			}
			if (pData != NULL)
				free(pData);
		}
		break;
	case ID_API_CALIBRATION_Apply:
		if (NO_PARAM(0, sizeof(CaliItem)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(CaliItem)) {
			printf("[%s][%s] SET_API_ID_CALIBRATION_Apply error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			CaliItem cali_item;
			char *pData = NULL;
			S32 data_size;

			memcpy(&cali_item, paramArray[0], sizeof(CaliItem));
			ret = load_whole_calibration_data(&pData, &data_size, cali_item);
			if (ret == 0) {
				if (cali_item == CALI_ITEN_AE) {
					ret = MI_ISP_CaliBVAVApply(channel, pData);
				} else if (cali_item == CALI_ITEN_AWB) {
					ret = MI_ISP_CaliAWBApply(channel, pData);
				} else if (cali_item == CALI_ITEN_OBC) {
					ret = MI_ISP_CaliOBApply(channel, pData);
				} else if (cali_item == CALI_ITEN_MINGAIN) {
					ret = MI_ISP_CaliMinGainApply(channel, pData);
				} else if (cali_item == CALI_ITEN_SHUTTERLINEARITY) {
					ret = MI_ISP_CaliShutterLinearityApply(channel, pData);
				} else if (cali_item == CALI_ITEN_GAINLINEARITY) {
					ret = MI_ISP_CaliGainLinearityApply(channel, pData);
				} else if (cali_item == CALI_ITEN_DPC) {
					ret = MI_ISP_CaliSDCApply(channel, pData);
				} else if (cali_item == CALI_ITEN_ALSC) {
					ret = MI_ISP_CaliALSCApply(channel, pData);
				} else if (cali_item == CALI_ITEN_FPN) {
					ret = MI_ISP_CaliFPNApply(channel, pData);
				}
				printf("ret=%d\n", ret);
			}
			if (pData != NULL)
				free(pData);
		}
		break;
	case ID_API_CALIBRATION_CaliData:
		printf("[%s->%d]:\n\n", __FUNCTION__, 2897);
		if (NO_PARAM(0, sizeof(CaliItem))) {
			printf("[%s][%s] ID_API_CALIBRATION_20_CaliData error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			char *pData = paramArray[1];
			CaliItem cali_item;
			CaliDataPath datapath;
			CaliDBInfo cali_db;
			S32 data_size = CmdLen - 4 - paramNum * 4 - (int)sizeof(CaliItem);

			if (data_size < 0 || NO_PARAM(1, data_size)) {
				printf("[%s][%s] ID_API_CALIBRATION_20_CaliData error param \n", __FILE__, __func__);
				ret = -1;
				break;
			}
			memcpy(&cali_item, paramArray[0], sizeof(CaliItem));
			printf("paramNum=%d\n", paramNum);
			printf("cali_item=%d\n", cali_item);
			ret = IQSERVER_read_calibration_db(&cali_db);
			if (cali_item == CALI_ITEN_AE) {
				if (ret == 0) {
					printf("cali_db.ae_path = %s\n", cali_db.ae_path);
					datapath.item = cali_item;
					strcpy(datapath.filepath, cali_db.ae_path);
					ret = IQSERVER_save_calibration_data(pData, data_size, datapath);
				}
			}
		}
		break;
	case ID_API_CALIBRATION_CaliDBPath:
		if (NO_PARAM(0, sizeof(CaliDBPath)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(CaliDBPath)) {
			printf("[%s][%s] ID_API_CALIBRATION_20_CaliDBPath error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			CaliDBPath db_path;

			memcpy(&db_path, paramArray[0], sizeof(CaliDBPath));
			db_path.path[sizeof(db_path.path) - 1] = '\0';
			ret = IQSERVER_set_calibration_db_path(db_path.path);
		}
		break;
	case ID_API_ISP_AFWindow:
		if (NO_PARAM(0, sizeof(AFWin_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(AFWin_t)) {
			printf("[%s][%s] ID_API_ISP_AFWindow error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			AFWin_t type;

			memcpy(&type, paramArray[0], sizeof(AFWin_t));
			ret = MI_ISP_SetAFWindow(channel, type);
		}
		break;
	case ID_API_ISP_AFFilter:
		if (NO_PARAM(0, sizeof(AFFilterAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(AFFilterAttr_t)) {
			printf("[%s][%s] ID_API_ISP_AFFilter error param \n", __FILE__, __func__);
			ret = -1;
		} else {
			AFFilterAttr_t type;

			memcpy(&type, paramArray[0], sizeof(AFFilterAttr_t));
			ret = MI_ISP_SetAFFilter(channel, type);
		}
		break;
	case ID_API_ISP_HDR16to12:
		if (NO_PARAM(0, sizeof(Hdr16to12Attr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(Hdr16to12Attr_t)) {
			printf("[%s][%s] ID_API_ISP_HDR16to12 \n", __FILE__, __func__);
			ret = -1;
		} else {
			Hdr16to12Attr_t type;

			memcpy(&type, paramArray[0], sizeof(Hdr16to12Attr_t));
			ret = MI_ISP_SetHDR16to12(channel, type);
		}
		break;
	case ID_API_ISP_ColorTransform:
		if (NO_PARAM(0, sizeof(ColortransAttr_t)) || CmdLen != 4 + paramNum * sizeof(U32) + sizeof(ColortransAttr_t)) {
			printf("[%s][%s] ID_API_ISP_ColorTransform \n", __FILE__, __func__);
			ret = -1;
		} else {
			ColortransAttr_t type;

			memcpy(&type, paramArray[0], sizeof(ColortransAttr_t));
			ret = MI_ISP_SetColorTrans(channel, type);
		}
		break;
	default:
		ret = -1;
		break;
	}
	printf("[%s][%s] end \n", __FILE__, __func__);

	if (ret != 0) {
		printf("[%s][%s] ret=%d \n", __FILE__, __func__, ret);
		*ResCode = IQ_RES_ERROR;
		ret = -1;
	} else {
		*ResCode = IQ_RES_OK;
	}
	return ret;
}

int SendResponseHeader(int Sock, IQ_RESPONSE_CODE_E ResCode, int DataLen)
{
	int ret;
	IQ_CMD_RESPONSE_S CmdResponse;

	if (Sock <= 0)
		return -1;

	CmdResponse.ResCode = ResCode;
	CmdResponse.DataLen = DataLen;
	ret = mst_NoBlock_Send(Sock, (char *)&CmdResponse, sizeof(CmdResponse));
	if (ret != sizeof(CmdResponse))
		return -1;
	return 0;
}

int SendResponseData(int Sock, char *SndBuf, int SndLen)
{
	int ret;

	if (Sock <= 0 || SndBuf == NULL || SndLen <= 0)
		return -1;

	ret = mst_NoBlock_Send(Sock, SndBuf, SndLen);
	if (ret != SndLen) {
		printf("[%s][%s][%d][%d]\n", __FILE__, __func__, ret, SndLen);
		return -1;
	}
	return 0;
}

int ParseAndHandleCmd(int Sock, IQ_CMD_HEADER_S CmdHeader)
{
	int ret;
	char *GetBuf = NULL;
	char *CmdData = NULL;
	char *SndData = NULL;
	int SndLen = 0;
	int SndBufAlloc = 0;
	IQ_RESPONSE_CODE_E ResCode = IQ_RES_OK;

	printf("[%s][%s] start \n", __FILE__, __func__);
	if (Sock <= 0)
		return -1;
	if (CmdHeader.CmdLen <= 1 || CmdHeader.CmdLen > CMD_LEN_MAX) {
		SendResponseHeader(Sock, IQ_RES_ERROR, 0);
		return -1;
	}

	CmdData = malloc(CmdHeader.CmdLen);
	ret = mst_NoBlock_Recv(Sock, CmdData, CmdHeader.CmdLen, CmdHeader.CmdLen);
	if (ret != CmdHeader.CmdLen) {
		printf("[%s][%s] receive error ret(%d)!=len(%d) \n", __FILE__, __func__, ret, CmdHeader.CmdLen);
		SendResponseHeader(Sock, IQ_RES_ERROR, 0);
		if (CmdData != NULL)
			free(CmdData);
		return -1;
	}

	switch (CmdHeader.CmdType) {
	case CAMERA_CMD_GET:
		GetBuf = malloc(CONFIG_BUF_SIZE);
		ret = GetConfigData(CmdData, CmdHeader.CmdLen, GetBuf, &SndLen, &ResCode);
		if (ret == 0)
			SndData = GetBuf;
		printf("[%s][%s] SndLen=0x%x\n", __FILE__, __func__, SndLen);
		break;
	case CAMERA_CMD_SET:
		ret = SetConfigData(CmdData, CmdHeader.CmdLen, &ResCode);
		break;
	case CAMERA_CMD_SET_MODE:
		ret = SetCameraMode(CmdData, CmdHeader.CmdLen, &ResCode);
		break;
	case CAMERA_CMD_GET_MODE:
		GetBuf = malloc(CONFIG_BUF_SIZE);
		ret = GetCameraMode(CmdData, CmdHeader.CmdLen, GetBuf, &SndLen, &ResCode);
		if (ret == 0)
			SndData = GetBuf;
		printf("[%s][%s] SndLen=0x%x\n", __FILE__, __func__, SndLen);
		break;
	case CAMERA_CMD_GET_PIC:
		SndLen = (g_width * (g_height + 31) + 512) * 2;
		SndData = malloc(SndLen);
		if (SndData == NULL) {
			printf("[%s][%s] SndData alloc failed\n", __FILE__, __func__);
			ret = -1;
			break;
		}
		SndBufAlloc = 1;
		ret = GetPictureData(CmdData, CmdHeader.CmdLen, SndData, &SndLen, &ResCode);
		break;
	case CAMERA_CMD_SET_API:
		ret = SetApi(CmdData, CmdHeader.CmdLen, &ResCode);
		break;
	case CAMERA_CMD_GET_API:
		GetBuf = malloc(API_BUF_SIZE);
		ret = GetApi(CmdData, CmdHeader.CmdLen, GetBuf, &SndLen, &ResCode);
		if (ret == 0)
			SndData = GetBuf;
		break;
	case CAMERA_CMD_DOWNLOAD_FILE:
		SndData = NULL;
		SndLen = 0;
		SndBufAlloc = 1;
		ret = DownloadFile(CmdData, CmdHeader.CmdLen, &SndData, &SndLen, &ResCode);
		break;
	default:
		ret = -1;
		break;
	}
	if (ret != 0)
		SndLen = 0;

	ret = SendResponseHeader(Sock, ResCode, SndLen);
	if (ret == 0 && SndLen > 0) {
		ret = SendResponseData(Sock, SndData, SndLen);
		printf("[%s][%s] send data ret = %d\n", __FILE__, __func__, ret);
	}

	if (SndBufAlloc)
		free(SndData);
	if (CmdData != NULL)
		free(CmdData);
	if (GetBuf != NULL)
		free(GetBuf);
	printf("[%s][%s] end \n", __FILE__, __func__);
	return ret;
}

void MiInit(void)
{
	SetDmemFixed();
	if (MI_ISP_Init() != 0)
		printf("[%s][%s] MI_ISP_Init failed \n", __FILE__, __func__);

	if (eMode == IQServer_Default) {
		g_jpeg_pixelFormat = iqserver_getProp_S32("iqserver.jpeg.pixelFormat", COLOR_FormatYUV420SemiPlanar);
		MiSetViChnAtrribute(VI_CHN, COLOR_FormatMstarSensor16bitRaw, USER_MODE);
		sleep(1);
		CurrentMode = MODE_RAW;
		EnableOpMode(VI_CHN, COLOR_FormatMstarSensor16bitRaw, VIDEO_PLAYLOAD_H264, USER_MODE);
	}
}

int MiExit(void)
{
	SetDmemUnfixed();
	if (DisableOpMode() != 0) {
		printf("[%s][%s] DisableOpMode failed \n", __FILE__, __func__);
		return -1;
	}
	return 0;
}
