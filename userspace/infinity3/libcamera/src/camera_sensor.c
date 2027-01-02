#include "camera_priv.h"
#include "drv_ms_clkpad.h"
#include "hal_ms_isp_i2c.h"
#include "hal_ms_isp_i2c_external.h"

#define SENSOR_CALL(func, ...) \
	strCameraInfo.pCamsensorHandle->sen_ctl.sen_##func(strCameraInfo.pCamsensorHandle, ##__VA_ARGS__)

MS_S32 MS_CAM_SetSensorMode(MS_CAM_SENSORMODETYPE *SensorMode)
{
	cam_ae_handle_t *ae = strCameraInfo.pAeHandle;
	u32 fps;

	if (!HANDLE_OK(ae, "AE"))
		return -1;
	fps = SensorMode->nFrameRate;
	ae->pAE_SetFFPS(ae, 0, fps);
	ae->pAE_SetLongShutterLVx10Thd(ae, fps > 15000 ? 0 : 255);
	return 0;
}

MS_CAM_S32 MS_CAM_GetSensorMode(MS_CAM_SENSORMODETYPE *SensorMode)
{
	if (!HANDLE_OK(strCameraInfo.pAeHandle, "AE"))
		return -1;
	SensorMode->nFrameRate = strCameraInfo.pAeHandle->pAE_GetFFPS(strCameraInfo.pAeHandle, 0);
	return SensorMode->nFrameRate;
}

static void read_sensor_id(MS_CAM_SENSOR_IDTYPE *SensorID)
{
	SENSOR_CALL(GetSensorID, &SensorID->sensor_id);
	strcpy((char *)SensorID->strSensor_id, strCameraInfo.pCamsensorHandle->cus_sensor_handle->model_id);
}

/* Works before cameraOpen too: the sensor is then powered for the question only. */
MS_CAM_S32 MS_CAM_GetSensorID(MS_CAM_SENSOR_IDTYPE *SensorID)
{
	if (strCameraInfo.pIspHalHandle != NULL) {
		read_sensor_id(SensorID);
		return 0;
	}

	camera_set_cfg_files();
	if (isp_hal_probe(&strCameraInfo.pIspHalHandle, NULL))
		return -1;
	Set_ISP_Pwr(FALSE);
	Set_ISP_Clk(ISP_CLK_86P4M);
	Select_SR_I2CPad(ISP_I2C_0);
	init_global_info(strCameraInfo.pIspHalHandle);
	strCameraInfo.pIspHandle = strCameraInfo.pIspHalHandle->isp_drv;
	ISP_DPRstEveryVsync(strCameraInfo.pIspHandle, TRUE);
	ISP_ICPASync(strCameraInfo.pIspHandle, FALSE);
	isp_i2c_init(&strCameraInfo.pI2cHandle, strCameraInfo.pIspHandle->i2c_cfg);
	strCameraInfo.pIspHalHandle->pHal_InputEnable(strCameraInfo.pIspHalHandle, FALSE);
	camsensor_probe(&strCameraInfo.pCamsensorHandle, strCameraInfo.pI2cHandle, strCameraInfo.pIspHalHandle);
	if (strCameraInfo.pCamsensorHandle == NULL)
		return -1;
	read_sensor_id(SensorID);
	camera_release_handles();
	return 0;
}

void CurrentRotateDegree(s32 *degree, u8 SetRotateDegree)
{
	static s32 Current_degree;

	if (SetRotateDegree == 1)
		Current_degree = *degree;
	else if (SetRotateDegree == 0)
		*degree = Current_degree;
}

static void set_orien(CUS_CAMSENSOR_ORIT orit)
{
	SENSOR_CALL(SetOrien, orit);
	strCameraInfo.pIqHandle->pIQ_ALSC_MirrorFlipTbl(strCameraInfo.pIqHandle, orit);
}

static void trigger_iq(void)
{
	strCameraInfo.pIqHandle->pIQ_IQTrigger(strCameraInfo.pIqHandle, 2, ENU_BLKMAX);
}

MS_CAM_S32 MS_CAM_SetRotate(MS_CAM_ROTATIONTYPE *RotateType)
{
	CUS_CAMSENSOR_ORIT sensor_cfg;
	bool transpose;
	u32 lineCnt;

	if (!HANDLE_OK(strCameraInfo.pIspHalHandle, "ISP HAL") ||
	    !HANDLE_OK(strCameraInfo.pCamsensorHandle, "Camera Sensor") || !HANDLE_OK(strCameraInfo.pIqHandle, "IQ"))
		return -1;
	ISP_LOG("********* SET ROT %d ***************\n", (int)RotateType->nRotation);
	switch (RotateType->nRotation) {
	case 0:
		transpose = FALSE;
		sensor_cfg = CUS_ORIT_M0F0;
		lineCnt = strCameraInfo.pSupportRes->height;
		break;
	case 90:
		transpose = TRUE;
		sensor_cfg = CUS_ORIT_M0F1;
		lineCnt = strCameraInfo.pSupportRes->width;
		break;
	case 180:
		transpose = FALSE;
		sensor_cfg = CUS_ORIT_M1F1;
		lineCnt = strCameraInfo.pSupportRes->height;
		break;
	case 270:
		transpose = TRUE;
		sensor_cfg = CUS_ORIT_M1F0;
		lineCnt = strCameraInfo.pSupportRes->width;
		break;
	default:
		return -1;
	}
	if (strCameraInfo.pIspHalHandle->pHal_SetTranspose(strCameraInfo.pIspHalHandle, transpose) < 0)
		return -1;
	set_orien(sensor_cfg);
	strCameraInfo.strCurResolution.degree = RotateType->nRotation;
	Set_AE_WinInfo(strCameraInfo.pIspHandle, strCameraInfo.pSupportRes->width, strCameraInfo.pSupportRes->height,
		       strCameraInfo.pSupportRes->width / 128, strCameraInfo.pSupportRes->height / 80,
		       strCameraInfo.strCurResolution.degree);
	ISP_SetIspOutputLineCountInt(strCameraInfo.pIspHandle, lineCnt);
	trigger_iq();
	return 0;
}

MS_CAM_S32 MS_CAM_GetRotate(MS_CAM_ROTATIONTYPE *RotateType)
{
	if (!HANDLE_OK(strCameraInfo.pIspHalHandle, "ISP HAL"))
		return -1;
	RotateType->nRotation = strCameraInfo.strCurResolution.degree;
	ISP_LOG("********* GET ROT %d ***************\n", (int)RotateType->nRotation);
	return 0;
}

/* The mirror the caller asks for, turned by the rotation the sensor already does. */
MS_CAM_S32 MS_CAM_SetMirror(MS_CAM_MIRRORTYPE *MirrorType)
{
	static const u8 orit[4][4] = {
		/* asked:      none           flip           mirror         both */
		[0] = { CUS_ORIT_M0F0, CUS_ORIT_M0F1, CUS_ORIT_M1F0, CUS_ORIT_M1F1 },
		[1] = { CUS_ORIT_M0F1, CUS_ORIT_M1F1, CUS_ORIT_M0F0, CUS_ORIT_M1F0 },
		[2] = { CUS_ORIT_M1F1, CUS_ORIT_M1F0, CUS_ORIT_M0F1, CUS_ORIT_M0F0 },
		[3] = { CUS_ORIT_M1F0, CUS_ORIT_M0F0, CUS_ORIT_M1F1, CUS_ORIT_M0F1 },
	};
	MS_MIRRORTYPE asked;
	int quarter;

	if (!HANDLE_OK(strCameraInfo.pCamsensorHandle, "Camera Sensor") || !HANDLE_OK(strCameraInfo.pIqHandle, "IQ"))
		return -1;
	switch (strCameraInfo.strCurResolution.degree) {
	case 0:
	case 90:
	case 180:
	case 270:
		quarter = strCameraInfo.strCurResolution.degree / 90;
		break;
	default:
		return -1;
	}
	asked = MirrorType->eMirror;
	if (asked != CAMSENSOR_FLIP && asked != CAMSENSOR_MIRROR && asked != CAMSENSOR_MIRROR_FLIP)
		asked = CAMSENSOR_NO_MIRROR_FLIP;
	strCameraInfo.strCurResolution.mirror_flip = asked;
	set_orien(orit[quarter][asked]);
	trigger_iq();
	return 0;
}

MS_CAM_S32 MS_CAM_GetMirror(MS_CAM_MIRRORTYPE *MirrorType)
{
	if (!HANDLE_OK(strCameraInfo.pIqHandle, "IQ"))
		return -1;
	MirrorType->eMirror = (MS_MIRRORTYPE)strCameraInfo.strCurResolution.mirror_flip;
	return 0;
}

MS_CAM_S32 MS_CAM_WriteI2C(MS_CAM_U32 SlaveAddr, MS_CAM_U32 AddrWidth, MS_CAM_U32 DataWidth, MS_CAM_U32 I2CSpeed,
			   MS_CAM_U32 Addr, MS_CAM_U32 Data)
{
	if (!HANDLE_OK(strCameraInfo.pI2cHandle, "I2C"))
		return -1;
	if (i2c_bus == ISP_I2C_0)
		return WriteI2C(strCameraInfo.pI2cHandle, SlaveAddr, AddrWidth, DataWidth, I2CSpeed, Addr, Data);
	return externalWriteI2C(strCameraInfo.pI2cHandle, SlaveAddr, AddrWidth, DataWidth, I2CSpeed, Addr, Data);
}

MS_CAM_S32 MS_CAM_ReadI2C(MS_CAM_U32 SlaveAddr, MS_CAM_U32 AddrWidth, MS_CAM_U32 DataWidth, MS_CAM_U32 I2CSpeed,
			  MS_CAM_U32 Addr, MS_CAM_U32 *data)
{
	if (!HANDLE_OK(strCameraInfo.pI2cHandle, "I2C"))
		return -1;
	if (i2c_bus == ISP_I2C_0)
		return ReadI2C(strCameraInfo.pI2cHandle, SlaveAddr, AddrWidth, DataWidth, I2CSpeed, Addr, data);
	return externalReadI2C(strCameraInfo.pI2cHandle, SlaveAddr, AddrWidth, DataWidth, I2CSpeed, Addr, data);
}

MS_CAM_S32 MS_CAM_ISP_QuerySensorInfo(MS_CAM_SENSORINFO *SensorInfo)
{
	if (!HANDLE_OK(strCameraInfo.pCamsensorHandle, "Camera Sensor"))
		return -1;
	SensorInfo->u4Width = strCameraInfo.pSupportRes->width;
	SensorInfo->u4Height = strCameraInfo.pSupportRes->height;
	SensorInfo->BayerID = strCameraInfo.pCamsensorHandle->bayer_id;
	SensorInfo->Precision = strCameraInfo.pCamsensorHandle->isp_cfg.data_prec;
	return 0;
}

MS_CAM_S32 MS_CAM_Sensor_CustDefineFunction(MS_CAM_U32 cmd_id, void *param)
{
	if (strCameraInfo.pCamsensorHandle->sen_ctl.sen_CustDefineFunction == NULL)
		return -1;
	return SENSOR_CALL(CustDefineFunction, cmd_id, param);
}

MS_CAM_S32 MS_CAM_Sensor_Reset(void)
{
	if (strCameraInfo.pCamsensorHandle->sen_ctl.sen_poweron == NULL ||
	    strCameraInfo.pCamsensorHandle->sen_ctl.sen_init == NULL)
		return -1;
	SENSOR_CALL(poweron);
	return SENSOR_CALL(init);
}
