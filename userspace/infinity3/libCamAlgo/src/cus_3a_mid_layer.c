#include <stdio.h>
#include <string.h>
#include "camlog.h"
#include "isp_cmd_list.h"
#include "isp_sys_api.h"
#include "libcamera.h"
#include "cus_3a_mid_layer.h"

#define AF_WIN_NUM 10
#define AWB_GAIN_MAX 0x2000

typedef struct {
	u32 prev_fcount;
	u64 FrameCount;
	BOOL ae_enabled;
	BOOL awb_enabled;
	BOOL af_enabled;
	ISP_AE_INTERFACE ae;
	ISP_AWB_INTERFACE awb;
	ISP_AF_INTERFACE af;
	struct list_head cmd_list;
	cus_cam_ae_handle_t *ae_handle;
	cus_cam_awb_handle_t *awb_handle;
	cus_cam_af_handle_t *af_handle;
	isp_hal_handle_t *isp;
	camsensor_handle_t *sensor;
} CameraGlobalStatus;

typedef struct {
	u32 Gain;
	u32 Shutter;
} SensorSetting;

typedef struct {
	u32 Gain;
} IspGain;

static CameraGlobalStatus g_camera_status;

u32 cus_awb_handle_release(cam_awb_handle_t *handle);
u32 cus_af_handle_release(cam_af_handle_t *handle);

void _NullFuncMessage(const char *str)
{
	printf("[CUS_3A] function not support at customer 3A algorithm!!!  <<%s>>\n", str);
}

/* The window is given in 1/1024 of the picture; the hardware needs a start of 2 or more. */
int af_win_trans(MS_CAM_AF_WIN *af_win_in, ISP_AF_WIN *af_win_out, int image_width,
		 int image_height)
{
	if (af_win_in->end_x > 1023) {
		af_win_in->end_x = 1023;
		printf("af win over range!!\n");
	}
	if (af_win_in->end_y > 1023) {
		af_win_in->end_y = 1023;
		printf("af win over range!!\n");
	}
	if (af_win_in->end_x <= af_win_in->start_x)
		return -1;
	if (af_win_in->end_y <= af_win_in->start_y)
		return -1;

	af_win_out->x_start = (af_win_in->start_x * image_width) >> 10;
	af_win_out->y_start = (af_win_in->start_y * image_height) >> 10;
	af_win_out->x_end = (af_win_in->end_x * image_width) >> 10;
	af_win_out->y_end = (af_win_in->end_y * image_height) >> 10;
	if (af_win_out->x_start < 2)
		af_win_out->x_start = 2;
	if (af_win_out->y_start < 2)
		af_win_out->y_start = 2;
	return 0;
}

void g_camera_status_init(void)
{
	INIT_LIST_HEAD(&g_camera_status.cmd_list);

	if (g_camera_status.ae.init && g_camera_status.ae_handle) {
		ISP_AE_INIT_PARAM param;
		u32 max = 0x400;
		u32 min = 0x400;
		CUS_SHUTTER_INFO shutter_info;

		param.Size = sizeof(param);
		param.FNx10 = 22;
		param.isp_gain = 0x400;
		param.isp_gain_max = 0x400 * 64;
		g_camera_status.sensor->sen_ctl.sen_GetAEGain(g_camera_status.sensor, &param.sensor_gain);
		g_camera_status.sensor->sen_ctl.sen_GetAEMinMaxGain(g_camera_status.sensor, &min, &max);
		param.sensor_gain_max = max;
		param.fps = g_camera_status.sensor->sen_ctl.sen_GetFPS(g_camera_status.sensor, 0);
		strcpy(param.sensor_id, g_camera_status.sensor->cus_sensor_handle->model_id);

		g_camera_status.sensor->sen_ctl.sen_GetShutterInfo(g_camera_status.sensor, &shutter_info);
		g_camera_status.sensor->sen_ctl.sen_GetAEUSecs(g_camera_status.sensor, &param.shutter);
		param.shutter = param.shutter * 1000;
		param.shutter_step = shutter_info.step;
		param.shutter_min = shutter_info.min;
		param.shutter_max = shutter_info.max;

		g_camera_status.ae.init(g_camera_status.ae.pdata, &param);
		g_camera_status.ae_enabled = TRUE;
	}

	if (g_camera_status.awb.init && g_camera_status.awb_handle) {
		g_camera_status.awb.init(g_camera_status.awb.pdata);
		g_camera_status.awb_enabled = TRUE;
	}

	if (g_camera_status.af.init && g_camera_status.af_handle) {
		ISP_AF_INIT_PARAM param;
		const camsensor_res *pSensorRes;
		ISP_AF_WIN af_win_tr;
		int i;

		memset(&param, 0, sizeof(param));
		g_camera_status.sensor->sen_ctl.sen_GetVideoRes(g_camera_status.sensor, &pSensorRes);
		param.Size = sizeof(param);
		for (i = 0; i < AF_WIN_NUM; i++) {
			param.af_stats_win[i].start_x = 458;
			param.af_stats_win[i].start_y = 418;
			param.af_stats_win[i].end_x = 566;
			param.af_stats_win[i].end_y = 606;
		}
		g_camera_status.af.init(g_camera_status.af.pdata, &param);
		for (i = 0; i < AF_WIN_NUM; i++) {
			int ret = af_win_trans(&param.af_stats_win[i], &af_win_tr,
					       pSensorRes->width, pSensorRes->height);

			if (ret == -1)
				printf("af win range error!!\n");
			g_camera_status.isp->pHal_AF_SetWins(g_camera_status.isp, af_win_tr, i);
		}
		g_camera_status.af_enabled = TRUE;
	}
}

void g_camera_status_uninit(void)
{
	if (g_camera_status.ae.release && g_camera_status.ae_enabled)
		g_camera_status.ae.release(g_camera_status.ae.pdata);
	if (g_camera_status.awb.release && g_camera_status.awb_enabled)
		g_camera_status.awb.release(g_camera_status.awb.pdata);
	if (g_camera_status.af.release && g_camera_status.af_enabled)
		g_camera_status.af.release(g_camera_status.af.pdata);
	g_camera_status.ae_enabled = FALSE;
	g_camera_status.awb_enabled = FALSE;
	g_camera_status.af_enabled = FALSE;
}

static void UpdateGlobalInfo(void)
{
	u32 k_fcount = g_camera_status.isp->FrameState->u4FrameCnt;

	g_camera_status.FrameCount += k_fcount - g_camera_status.prev_fcount;
	g_camera_status.prev_fcount = k_fcount;
}

static int _AE_GetGain(cam_ae_handle_t *handle, u32 *gain)
{
	cus_cam_ae_handle_t *hnd = (cus_cam_ae_handle_t *)handle;

	*gain = (hnd->sensor_gain * hnd->isp_gain) >> 10;
	return 0;
}

static int _AE_SetLongShutterLVx10Thd(cam_ae_handle_t *handle, u32 u4LVx10)
{
	return 0;
}

static int _AE_SetFFPS(cam_ae_handle_t *handle, u32 eCtrl, u32 fps)
{
	cus_cam_ae_handle_t *hnd = (cus_cam_ae_handle_t *)handle;
	ms_cus_sensor *sensor = hnd->ae_if.sensor->cus_sensor_handle;

	sensor->pCus_sensor_SetFPS(sensor, fps);
	return 0;
}

static u32 _AE_GetCurLV(cam_ae_handle_t *handle)
{
	return 100;
}

static s32 _AE_GetCurBV(cam_ae_handle_t *handle)
{
	return 0x14000;
}

static bool _AE_isReachBoundary(cam_ae_handle_t *handle)
{
	return FALSE;
}

static int _AE_GetFlicker(cam_ae_handle_t *handle, AE_BANDING *bs)
{
	*bs = BANDING_50HZ;
	return 0;
}

static int _AE_GetISO(cam_ae_handle_t *handle, u32 *iso)
{
	*iso = 0;
	return 0;
}

static int _AE_StateMachine(cam_ae_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_ChangeSensor(cam_ae_handle_t *handle, camsensor_handle_t *sensor)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_ProcessCMD(cam_ae_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_Enable(cam_ae_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_Disable(cam_ae_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_Pause(cam_ae_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_Resume(cam_ae_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetSMState(cam_ae_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static void _AE_TESTPIN(cam_ae_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
}

static int _AE_SetTarget(cam_ae_handle_t *handle, INTP_LUT *target)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetTarget(cam_ae_handle_t *handle, INTP_LUT *target)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetExpMode(cam_ae_handle_t *handle, AE_EXP_MODE mode)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetExpMode(cam_ae_handle_t *handle, AE_EXP_MODE *mode)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetOpMode(cam_ae_handle_t *handle, AE_OP_MODE mode)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetSV(cam_ae_handle_t *handle, u32 u4ISO)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetSV(cam_ae_handle_t *handle, u32 *u4ISO)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetTV(cam_ae_handle_t *handle, u32 u4US)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetTV(cam_ae_handle_t *handle, u32 *u4US)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetAV(cam_ae_handle_t *handle, u32 u4FNx10)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetAV(cam_ae_handle_t *handle, u32 *u4FNx10)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetManualExpo(cam_ae_handle_t *handle, u32 u4FNx10, u32 u4ISO, u32 u4US)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetManualExpo(cam_ae_handle_t *handle, u32 *u4FNx10, u32 *u4ISO, u32 *u4US)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetCurExpo(cam_ae_handle_t *handle, u32 *u4FNx10, u32 *u4ISO, u32 *u4US)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetManualExpoWGain(cam_ae_handle_t *handle, u32 u4FNx10, u32 u4SensorGain,
				  u32 u4ISPGain, u32 u4US)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetManualExpoWGain(cam_ae_handle_t *handle, u32 *u4FNx10, u32 *u4SensorGain,
				  u32 *u4ISPGain, u32 *u4US)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetCurExpoWGain(cam_ae_handle_t *handle, u32 *u4FNx10, u32 *u4SensorGain,
			       u32 *u4ISPGain, u32 *u4US)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetMinMaxShutterUS(cam_ae_handle_t *handle, u32 u4MinShutterUS, u32 u4MaxShutterUS)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetMinMaxShutterUS(cam_ae_handle_t *handle, u32 *u4MinShutterUS, u32 *u4MaxShutterUS)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetMinMaxAperture(cam_ae_handle_t *handle, u32 u4MinAperture, u32 u4MaxAperture)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int pAE_GetMinMaxAperture(cam_ae_handle_t *handle, u32 *u4MinAperture, u32 *u4MaxAperture)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetLongShutterLVx10Thd(cam_ae_handle_t *handle, u32 *u4LVx10)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetMaxGains(cam_ae_handle_t *handle, u32 u4MaxISPGain, u32 u4MaxSensorGain)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetMaxGains(cam_ae_handle_t *handle, u32 *u4MaxISPGain, u32 *u4MaxSensorGain)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetMinGains(cam_ae_handle_t *handle, u32 u4MinISPGain, u32 u4MinSensorGain)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetMinGains(cam_ae_handle_t *handle, u32 *u4MinISPGain, u32 *u4MinSensorGain)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetPlainExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *strPlainExpoTbl)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetPlainExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *strPlainExpoTbl)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetEVComp(cam_ae_handle_t *handle, s32 i4EV)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetEVComp(cam_ae_handle_t *handle, s32 *i4EV)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetEVGrad(cam_ae_handle_t *handle, u32 grad)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetEVGrad(cam_ae_handle_t *handle, u32 *grad)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetCaliType(cam_ae_handle_t *handle, AE_CALI type)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetFastMode(cam_ae_handle_t *handle, bool enable)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetConvergeThd(cam_ae_handle_t *handle, u32 Inthd, u32 Outthd)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetConvergeThd(cam_ae_handle_t *handle, u32 *Inthd, u32 *Outthd)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetConvergeSpeed(cam_ae_handle_t *handle, u32 *speed_X, u32 *speed_Y)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetConvergeSpeed(cam_ae_handle_t *handle, u32 *speed_X, u32 *speed_Y)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetAEStrategy(cam_ae_handle_t *handle, AE_STRATEGY_PARAM strParam)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetAEStrategy(cam_ae_handle_t *handle, AE_STRATEGY_PARAM *strParam)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetAEStrategyProp(cam_ae_handle_t *handle, u32 u4Strength, u32 u4Sensitivity)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetAEStrategyProp(cam_ae_handle_t *handle, u32 *u4Strength, u32 *u4Sensitivity)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static bool _AE_isStable(cam_ae_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return FALSE;
}

static bool _AE_needFlash(cam_ae_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return FALSE;
}

static int _AE_SetFlash(cam_ae_handle_t *handle, bool enable)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_Plain2Apex(cam_ae_handle_t *handle, AE_EV_CONV *pConv)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_Apex2Plain(cam_ae_handle_t *handle, AE_EV_CONV *pConv)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static u32 _AE_GetISO2Gain(cam_ae_handle_t *handle, u32 u4ISO)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static u32 _AE_GetSV2Gain(cam_ae_handle_t *handle, s32 u4SVxBASE)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static u32 _AE_GetTV2USec(cam_ae_handle_t *handle, s32 i4TVxBASE)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static u32 _AE_GetLV(cam_ae_handle_t *handle, AE_APEX_EXPO expo)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetNightVisionThd(cam_ae_handle_t *handle, s32 i4MinTurnOnBV, s32 i4MaxTurnOffBV)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static bool _AE_needIRLED(cam_ae_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return FALSE;
}

static int _AE_SetCalibrationData(cam_ae_handle_t *handle, AE_CALIDATA strCaliData)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static u32 _AE_GetAvgY(cam_ae_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static u32 _AE_GetHist(cam_ae_handle_t *handle, u32 *pHist128)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static u32 _AE_GetLumY(cam_ae_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static u32 _AE_CalLumY(cam_ae_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetAEWinWgtType(cam_ae_handle_t *handle, AE_WIN_WGT wght)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetAEWinWgt(cam_ae_handle_t *handle, AE_WIN_WGT wght, u32 *pWghtTbl)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetAEWinWgtType(cam_ae_handle_t *handle, AE_WIN_WGT *wght)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetAEWinWgt(cam_ae_handle_t *handle, AE_WIN_WGT wght, u32 *pWghtTbl)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetNthWin(cam_ae_handle_t *handle, int idx, AE_WIN win)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetNumWin(cam_ae_handle_t *handle, int *num)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetNthObjWin(cam_ae_handle_t *handle, int idx, AE_WIN win)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetNumObjWin(cam_ae_handle_t *handle, int *num)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetAEWin(cam_ae_handle_t *handle, int x, int y, int width, int height)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static u32 _AE_GetFFPS(cam_ae_handle_t *handle, int path)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetISO(cam_ae_handle_t *handle, bool auto_en, u32 iso)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetGain(cam_ae_handle_t *handle, u32 gain)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetScene(cam_ae_handle_t *handle, AE_SCENE *scene)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetScene(cam_ae_handle_t *handle, AE_SCENE scene)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetFlicker(cam_ae_handle_t *handle, AE_BANDING bs)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetFlickerMode(cam_ae_handle_t *handle, AE_FLICKER_MODE mode)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetFlickerMode(cam_ae_handle_t *handle, AE_FLICKER_MODE *mode)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetMV(cam_ae_handle_t *handle, s32 *i4Vectors)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetAvgRGB(cam_ae_handle_t *handle, u8 *pRGB)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetWDRRatio(cam_ae_handle_t *handle, u32 *pRatio)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetWDREnable(cam_ae_handle_t *handle, bool enable)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetWDREnable(cam_ae_handle_t *handle, bool *enable)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetDebugInfo(cam_ae_handle_t *handle, void *pDbgBuf)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetDebugInfoByItem(cam_ae_handle_t *handle, u32 u4Item)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetDebugInfoByItem(cam_ae_handle_t *handle, u32 u4Item)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_GetParamFromCfg(cam_ae_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AE_SetParamToCfg(cam_ae_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static void init_ae_interface(cus_cam_ae_handle_t *handle)
{
	cam_ae_handle_t *ae_if = &handle->ae_if;

	ae_if->pAE_StateMachine = _AE_StateMachine;
	ae_if->pAE_ChangeSensor = _AE_ChangeSensor;
	ae_if->pAE_ProcessCMD = _AE_ProcessCMD;
	ae_if->pAE_Enable = _AE_Enable;
	ae_if->pAE_Disable = _AE_Disable;
	ae_if->pAE_Pause = _AE_Pause;
	ae_if->pAE_Resume = _AE_Resume;
	ae_if->pAE_GetSMState = _AE_GetSMState;
	ae_if->pAE_TESTPIN = _AE_TESTPIN;
	ae_if->pAE_SetTarget = _AE_SetTarget;
	ae_if->pAE_GetTarget = _AE_GetTarget;
	ae_if->pAE_SetExpMode = _AE_SetExpMode;
	ae_if->pAE_GetExpMode = _AE_GetExpMode;
	ae_if->pAE_SetOpMode = _AE_SetOpMode;
	ae_if->pAE_SetSV = _AE_SetSV;
	ae_if->pAE_GetSV = _AE_GetSV;
	ae_if->pAE_SetTV = _AE_SetTV;
	ae_if->pAE_GetTV = _AE_GetTV;
	ae_if->pAE_SetAV = _AE_SetAV;
	ae_if->pAE_GetAV = _AE_GetAV;
	ae_if->pAE_SetManualExpo = _AE_SetManualExpo;
	ae_if->pAE_GetManualExpo = _AE_GetManualExpo;
	ae_if->pAE_GetCurExpo = _AE_GetCurExpo;
	ae_if->pAE_SetManualExpoWGain = _AE_SetManualExpoWGain;
	ae_if->pAE_GetManualExpoWGain = _AE_GetManualExpoWGain;
	ae_if->pAE_GetCurExpoWGain = _AE_GetCurExpoWGain;
	ae_if->pAE_SetMinMaxShutterUS = _AE_SetMinMaxShutterUS;
	ae_if->pAE_GetMinMaxShutterUS = _AE_GetMinMaxShutterUS;
	ae_if->pAE_SetMinMaxAperture = _AE_SetMinMaxAperture;
	ae_if->pAE_GetMinMaxAperture = pAE_GetMinMaxAperture;
	ae_if->pAE_SetLongShutterLVx10Thd = _AE_SetLongShutterLVx10Thd;
	ae_if->pAE_GetLongShutterLVx10Thd = _AE_GetLongShutterLVx10Thd;
	ae_if->pAE_SetMaxGains = _AE_SetMaxGains;
	ae_if->pAE_GetMaxGains = _AE_GetMaxGains;
	ae_if->pAE_SetMinGains = _AE_SetMinGains;
	ae_if->pAE_GetMinGains = _AE_GetMinGains;
	ae_if->pAE_SetPlainExpTbl = _AE_SetPlainExpTbl;
	ae_if->pAE_GetPlainExpTbl = _AE_GetPlainExpTbl;
	ae_if->pAE_SetEVComp = _AE_SetEVComp;
	ae_if->pAE_GetEVComp = _AE_GetEVComp;
	ae_if->pAE_SetEVGrad = _AE_SetEVGrad;
	ae_if->pAE_GetEVGrad = _AE_GetEVGrad;
	ae_if->pAE_SetCaliType = _AE_SetCaliType;
	ae_if->pAE_SetFastMode = _AE_SetFastMode;
	ae_if->pAE_SetConvergeThd = _AE_SetConvergeThd;
	ae_if->pAE_GetConvergeThd = _AE_GetConvergeThd;
	ae_if->pAE_SetConvergeSpeed = _AE_SetConvergeSpeed;
	ae_if->pAE_GetConvergeSpeed = _AE_GetConvergeSpeed;
	ae_if->pAE_SetAEStrategy = _AE_SetAEStrategy;
	ae_if->pAE_GetAEStrategy = _AE_GetAEStrategy;
	ae_if->pAE_SetAEStrategyProp = _AE_SetAEStrategyProp;
	ae_if->pAE_GetAEStrategyProp = _AE_GetAEStrategyProp;
	ae_if->pAE_isStable = _AE_isStable;
	ae_if->pAE_isReachBoundary = _AE_isReachBoundary;
	ae_if->pAE_needFlash = _AE_needFlash;
	ae_if->pAE_SetFlash = _AE_SetFlash;
	ae_if->pAE_Plain2Apex = _AE_Plain2Apex;
	ae_if->pAE_Apex2Plain = _AE_Apex2Plain;
	ae_if->pAE_GetISO2Gain = _AE_GetISO2Gain;
	ae_if->pAE_GetSV2Gain = _AE_GetSV2Gain;
	ae_if->pAE_GetTV2USec = _AE_GetTV2USec;
	ae_if->pAE_GetLV = _AE_GetLV;
	ae_if->pAE_GetCurLV = _AE_GetCurLV;
	ae_if->pAE_GetCurBV = _AE_GetCurBV;
	ae_if->pAE_SetNightVisionThd = _AE_SetNightVisionThd;
	ae_if->pAE_needIRLED = _AE_needIRLED;
	ae_if->pAE_SetCalibrationData = _AE_SetCalibrationData;
	ae_if->pAE_GetAvgY = _AE_GetAvgY;
	ae_if->pAE_GetHist = _AE_GetHist;
	ae_if->pAE_GetLumY = _AE_GetLumY;
	ae_if->pAE_CalLumY = _AE_CalLumY;
	ae_if->pAE_SetAEWinWgtType = _AE_SetAEWinWgtType;
	ae_if->pAE_SetAEWinWgt = _AE_SetAEWinWgt;
	ae_if->pAE_GetAEWinWgtType = _AE_GetAEWinWgtType;
	ae_if->pAE_GetAEWinWgt = _AE_GetAEWinWgt;
	ae_if->pAE_SetNthWin = _AE_SetNthWin;
	ae_if->pAE_GetNumWin = _AE_GetNumWin;
	ae_if->pAE_SetNthObjWin = _AE_SetNthObjWin;
	ae_if->pAE_GetNumObjWin = _AE_GetNumObjWin;
	ae_if->pAE_SetAEWin = _AE_SetAEWin;
	ae_if->pAE_GetFFPS = _AE_GetFFPS;
	ae_if->pAE_SetFFPS = _AE_SetFFPS;
	ae_if->pAE_SetISO = _AE_SetISO;
	ae_if->pAE_GetISO = _AE_GetISO;
	ae_if->pAE_SetGain = _AE_SetGain;
	ae_if->pAE_GetGain = _AE_GetGain;
	ae_if->pAE_GetScene = _AE_GetScene;
	ae_if->pAE_SetScene = _AE_SetScene;
	ae_if->pAE_GetFlicker = _AE_GetFlicker;
	ae_if->pAE_SetFlicker = _AE_SetFlicker;
	ae_if->pAE_SetFlickerMode = _AE_SetFlickerMode;
	ae_if->pAE_GetFlickerMode = _AE_GetFlickerMode;
	ae_if->pAE_GetMV = _AE_GetMV;
	ae_if->pAE_GetAvgRGB = _AE_GetAvgRGB;
	ae_if->pAE_GetWDRRatio = _AE_GetWDRRatio;
	ae_if->pAE_SetWDREnable = _AE_SetWDREnable;
	ae_if->pAE_GetWDREnable = _AE_GetWDREnable;
	ae_if->pAE_GetDebugInfo = _AE_GetDebugInfo;
	ae_if->pAE_SetDebugInfoByItem = _AE_SetDebugInfoByItem;
	ae_if->pAE_GetDebugInfoByItem = _AE_GetDebugInfoByItem;
	ae_if->pAE_GetParamFromCfg = _AE_GetParamFromCfg;
	ae_if->pAE_SetParamToCfg = _AE_SetParamToCfg;
}

u32 cus_ae_handle_init(cam_ae_handle_t **phandle, isp_hal_handle_t *isp, camsensor_handle_t *sensor)
{
	cus_cam_ae_handle_t *handle = IspSysMalloc(sizeof(*handle));
	cam_ae_handle_t *ae_if = &handle->ae_if;
	ms_cus_sensor *_sensor;

	memset(handle, 0, sizeof(*handle));
	ae_if->sensor = sensor;
	ae_if->isp = isp;
	init_ae_interface(handle);
	ae_if->release = cus_ae_handle_release;

	handle->sensor_shutter = 16000000;
	handle->isp_gain = 0x400;
	handle->sensor_gain = 0x400;
	isp->pHal_AE_SetISPDigitalGain(isp, handle->isp_gain);
	_sensor = ae_if->sensor->cus_sensor_handle;
	_sensor->pCus_sensor_SetAEGain(_sensor, handle->sensor_gain);
	_sensor->pCus_sensor_SetAEUSecs(_sensor, handle->sensor_shutter / 1000);

	*phandle = ae_if;
	g_camera_status.ae_handle = handle;
	g_camera_status.isp = isp;
	g_camera_status.sensor = sensor;
	return 0;
}

u32 cus_ae_handle_release(cam_ae_handle_t *handle)
{
	g_camera_status.ae_handle = NULL;
	IspSysFree(handle);
	return 0;
}

static int _AWB_GetWBIspGain(cam_awb_handle_t *handle, AWB_ISP_GAIN *IspGain)
{
	IspGain->Rgain = handle->sCurIspGain.Rgain;
	IspGain->Grgain = handle->sCurIspGain.Grgain;
	IspGain->Gbgain = handle->sCurIspGain.Gbgain;
	IspGain->Bgain = handle->sCurIspGain.Bgain;
	return 0;
}

static int _AWB_GetColorTemp(cam_awb_handle_t *handle, u16 *ColorTemp)
{
	*ColorTemp = handle->u2ColorTemp;
	return 0;
}

static int _AWB_SetAllGain(cam_awb_handle_t *handle, MWB_GAIN sAwbGain)
{
	IQ_WBG_CFG wbg_cfg;

	if (sAwbGain.u2Rgain >= AWB_GAIN_MAX || sAwbGain.u2Grgain >= AWB_GAIN_MAX ||
	    sAwbGain.u2Gbgain >= AWB_GAIN_MAX || sAwbGain.u2Bgain >= AWB_GAIN_MAX)
		printf("[%s] Gain out of range\n", __FUNCTION__);

	wbg_cfg.dither = 0;
	wbg_cfg.before_denoise = 0;
	wbg_cfg.r_offset = 0;
	wbg_cfg.r_gain = sAwbGain.u2Rgain;
	wbg_cfg.gr_offset = 0;
	wbg_cfg.gr_gain = sAwbGain.u2Grgain;
	wbg_cfg.gb_offset = 0;
	wbg_cfg.gb_gain = sAwbGain.u2Gbgain;
	wbg_cfg.b_offset = 0;
	wbg_cfg.b_gain = sAwbGain.u2Bgain;

	handle->sCurIspGain.Rgain = sAwbGain.u2Rgain;
	handle->sCurIspGain.Grgain = sAwbGain.u2Grgain;
	handle->sCurIspGain.Gbgain = sAwbGain.u2Gbgain;
	handle->sCurIspGain.Bgain = sAwbGain.u2Bgain;

	g_camera_status.isp->pHal_IQ_WBG_Cfg(g_camera_status.isp, wbg_cfg);
	return 0;
}

static int _AWB_ApplyGain(cam_awb_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_InitParameters(cam_awb_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_InitCaliParam(cam_awb_handle_t *handle, bool bLock)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_CalcSumGain(cam_awb_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetStatistics(cam_awb_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static bool _AWB_isConverged(cam_awb_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return FALSE;
}

static int _AWB_Process(cam_awb_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetOpMode(cam_awb_handle_t *handle, u16 *OpMode)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetOpMode(cam_awb_handle_t *handle, AWB_OP_MODE mode)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetApiState(cam_awb_handle_t *handle, AWB_API_STATE state)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetApiState(cam_awb_handle_t *handle, AWB_API_STATE *state)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetApiMode(cam_awb_handle_t *handle, AWB_API_MODE mode)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetApiMode(cam_awb_handle_t *handle, AWB_API_MODE *mode)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetMode(cam_awb_handle_t *handle, AWB_MODE mode)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetScene(cam_awb_handle_t *handle, AWB_SCENE scene)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetFastMode(cam_awb_handle_t *handle, bool enable)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetAWBWin(cam_awb_handle_t *handle, ISP_AEAWB_WIN awb_win)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static u8 _AWB_WaitAWBStable(cam_awb_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetGain(cam_awb_handle_t *handle, AWB_GAIN awb_gain)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetCheckingIROff(cam_awb_handle_t *handle, bool enable)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetGain(cam_awb_handle_t *handle, AWB_GAIN *awb_gain)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static bool _AWB_GetLockStatus(cam_awb_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return FALSE;
}

static bool _AWB_GetLockSupport(cam_awb_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return FALSE;
}

static u8 _AWB_IsStable(cam_awb_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_Enable(cam_awb_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_Disable(cam_awb_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetSMState(cam_awb_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_Pause(cam_awb_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_Resume(cam_awb_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetConvergeSpeed(cam_awb_handle_t *handle, u16 *speed)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetConvergeSpeed(cam_awb_handle_t *handle, u16 speed)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetConvergeThd(cam_awb_handle_t *handle, u8 *threshold)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetConvergeThd(cam_awb_handle_t *handle, u8 threshold)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetGainStrength(cam_awb_handle_t *handle, u8 *RGstreh, u8 *BGstreh)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetGainStrength(cam_awb_handle_t *handle, u8 RGstreh, u8 BGstreh)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetCtHighLow(cam_awb_handle_t *handle, u16 uHighCT, u16 uLowCT)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetCtHighLow(cam_awb_handle_t *handle, u16 *uHighCT, u16 *uLowCT)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetAwbAttr(cam_awb_handle_t *handle, AWB_ATTR_S *pAwbAttr)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetAwbAttr(cam_awb_handle_t *handle, AWB_ATTR_S *sAwbAttr)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetAwbAlgType(cam_awb_handle_t *handle, u16 *eAwbAlgType)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetAwbAlgType(cam_awb_handle_t *handle, u16 eAwbAlgType)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetMwbAttr(cam_awb_handle_t *handle, MWB_ATTR_S *pMwbAttr)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetMwbAttr(cam_awb_handle_t *handle, MWB_ATTR_S *sMwbAttr)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetUserExtraArea(cam_awb_handle_t *handle, AWB_EXTRA_LT_S *pExtraAttr)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetUserExtraArea(cam_awb_handle_t *handle, AWB_EXTRA_LT_S pExtraAttr)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetCTCalibParam(cam_awb_handle_t *handle, AWB_CT_CALIB_S *pAwbCalib)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetCTCalibParam(cam_awb_handle_t *handle, AWB_CT_CALIB_S *pAwbCalib)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetUnitCalibGain(cam_awb_handle_t *handle, u16 *Rgain, u16 *Bgain)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_VerifyUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_ATTR_S *sCalibData)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_DoUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_STATE nCalibState,
				  AWB_UNIT_CALIB_ATTR_S *sCalibData)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_ApplyUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_ATTR_S *sCalibData)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetLightAreaScale(cam_awb_handle_t *handle, u8 *uAreaScale)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetLightAreaScale(cam_awb_handle_t *handle, u8 uAreaScale)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetCalibGlobalAttr(cam_awb_handle_t *handle, AWB_CALIB_GLOBAL_S *pCalibAttr)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetCalibGlobalAttr(cam_awb_handle_t *handle, AWB_CALIB_GLOBAL_S sCalibAttr)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetCtLimit(cam_awb_handle_t *handle, AWB_CT_LIMIT_ATTR_S *sCtLimit)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetCtLimit(cam_awb_handle_t *handle, AWB_CT_LIMIT_ATTR_S sCtLimit)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetCtWeight(cam_awb_handle_t *handle, u16 u2ColorTemp, u8 uLvValue, u8 *uWeight)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetCtWeight(cam_awb_handle_t *handle, u16 u2ColorTemp, u8 uLvValue, u8 uWeight)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetLvColorTempWeight(cam_awb_handle_t *handle, u16 uLvIndex, u16 *pWeight)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetLvColorTempWeight(cam_awb_handle_t *handle, u16 uLvIndex, u16 *pWeight)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetPreferRRatio(cam_awb_handle_t *handle, u16 uLvIndex, u16 *pRatio)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetPreferRRatio(cam_awb_handle_t *handle, u16 uLvIndex, u16 *pRatio)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetPreferBRatio(cam_awb_handle_t *handle, u16 uLvIndex, u16 *pRatio)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetPreferBRatio(cam_awb_handle_t *handle, u16 uLvIndex, u16 *pRatio)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetWpWeight(cam_awb_handle_t *handle, u16 *pWeight)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetWpWeight(cam_awb_handle_t *handle, u16 *pWeight)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_StateMachineCB(cam_awb_handle_t *awbhandle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_StateMachine(cam_awb_handle_t *awbhandle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetControlMode(cam_awb_handle_t *handle, u16 mode)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetControlMode(cam_awb_handle_t *handle, u16 *mode)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetCTStatistics(cam_awb_handle_t *handle, u16 *u2Width, u16 *u2Height,
				u16 *pStatisX, u16 *pStatisY)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetCalibrationData(cam_awb_handle_t *handle, u32 *pData, u16 data_length)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetDebugInfo(cam_awb_handle_t *handle, void *pDbgInfo)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetDebugInfoByItem(cam_awb_handle_t *handle, void *pDbgBuf, u32 u4Item)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetDebugInfoByItem(cam_awb_handle_t *handle, void *pDbgBuf, u32 u4Item)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_GetParamFromCfg(cam_awb_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AWB_SetParamToCfg(cam_awb_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static void _AWB_GetDebugLevel(cam_awb_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
}

static void _AWB_SetDebugParam(cam_awb_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
}

static void _AWB_TESTPIN(cam_awb_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
}

static void init_awb_interface(cus_cam_awb_handle_t *handle)
{
	cam_awb_handle_t *awb_if = &handle->awb_if;

	awb_if->sCurIspGain.Rgain = 1024;
	awb_if->sCurIspGain.Grgain = 1024;
	awb_if->sCurIspGain.Gbgain = 1024;
	awb_if->sCurIspGain.Bgain = 1024;
	awb_if->u2ColorTemp = 6000;
	awb_if->pAWB_SetApiState = _AWB_SetApiState;
	awb_if->pAWB_GetApiState = _AWB_GetApiState;
	awb_if->pAWB_SetApiMode = _AWB_SetApiMode;
	awb_if->pAWB_GetApiMode = _AWB_GetApiMode;
	awb_if->pAWB_SetMode = _AWB_SetMode;
	awb_if->pAWB_GetOpMode = _AWB_GetOpMode;
	awb_if->pAWB_SetOpMode = _AWB_SetOpMode;
	awb_if->pAWB_SetScene = _AWB_SetScene;
	awb_if->pAWB_SetControlMode = _AWB_SetControlMode;
	awb_if->pAWB_GetControlMode = _AWB_GetControlMode;
	awb_if->pAWB_StateMachine = _AWB_StateMachine;
	awb_if->pAWB_StateMachineCB = _AWB_StateMachineCB;
	awb_if->pAWB_SetFastMode = _AWB_SetFastMode;
	awb_if->pAWB_SetAWBWin = _AWB_SetAWBWin;
	awb_if->pAWB_SetConvergeSpeed = _AWB_SetConvergeSpeed;
	awb_if->pAWB_GetConvergeSpeed = _AWB_GetConvergeSpeed;
	awb_if->pAWB_SetCheckingIROff = _AWB_SetCheckingIROff;
	awb_if->pAWB_WaitAWBStable = _AWB_WaitAWBStable;
	awb_if->pAWB_isConverged = _AWB_isConverged;
	awb_if->pAWB_IsStable = _AWB_IsStable;
	awb_if->pAWB_Pause = _AWB_Pause;
	awb_if->pAWB_Resume = _AWB_Resume;
	awb_if->pAWB_Enable = _AWB_Enable;
	awb_if->pAWB_Disable = _AWB_Disable;
	awb_if->pAWB_GetSMState = _AWB_GetSMState;
	awb_if->pAWB_InitParameters = _AWB_InitParameters;
	awb_if->pAWB_InitCaliParam = _AWB_InitCaliParam;
	awb_if->pAWB_GetStatistics = _AWB_GetStatistics;
	awb_if->pAWB_Process = _AWB_Process;
	awb_if->pAWB_SetGain = _AWB_SetGain;
	awb_if->pAWB_GetGain = _AWB_GetGain;
	awb_if->pAWB_ApplyGain = _AWB_ApplyGain;
	awb_if->pAWB_GetLockStatus = _AWB_GetLockStatus;
	awb_if->pAWB_GetLockSupport = _AWB_GetLockSupport;
	awb_if->pAWB_CalcSumGain = _AWB_CalcSumGain;
	awb_if->pAWB_SetCalibrationData = _AWB_SetCalibrationData;
	awb_if->pAWB_GetConvergeThd = _AWB_GetConvergeThd;
	awb_if->pAWB_SetConvergeThd = _AWB_SetConvergeThd;
	awb_if->pAWB_SetAllGain = _AWB_SetAllGain;
	awb_if->pAWB_GetAwbAttr = _AWB_GetAwbAttr;
	awb_if->pAWB_SetAwbAttr = _AWB_SetAwbAttr;
	awb_if->pAWB_GetMwbAttr = _AWB_GetMwbAttr;
	awb_if->pAWB_SetMwbAttr = _AWB_SetMwbAttr;
	awb_if->pAWB_GetColorTemp = _AWB_GetColorTemp;
	awb_if->pAWB_GetWBIspGain = _AWB_GetWBIspGain;
	awb_if->pAWB_GetLightAreaScale = _AWB_GetLightAreaScale;
	awb_if->pAWB_SetLightAreaScale = _AWB_SetLightAreaScale;
	awb_if->pAWB_GetCalibGlobalAttr = _AWB_GetCalibGlobalAttr;
	awb_if->pAWB_SetCalibGlobalAttr = _AWB_SetCalibGlobalAttr;
	awb_if->pAWB_GetGainStrength = _AWB_GetGainStrength;
	awb_if->pAWB_SetGainStrength = _AWB_SetGainStrength;
	awb_if->pAWB_GetUserExtraArea = _AWB_GetUserExtraArea;
	awb_if->pAWB_SetUserExtraArea = _AWB_SetUserExtraArea;
	awb_if->pAWB_GetAwbAlgType = _AWB_GetAwbAlgType;
	awb_if->pAWB_SetAwbAlgType = _AWB_SetAwbAlgType;
	awb_if->pAWB_GetCtHighLow = _AWB_GetCtHighLow;
	awb_if->pAWB_SetCtHighLow = _AWB_SetCtHighLow;
	awb_if->pAWB_GetCtLimit = _AWB_GetCtLimit;
	awb_if->pAWB_SetCtLimit = _AWB_SetCtLimit;
	awb_if->pAWB_GetCtWeight = _AWB_GetCtWeight;
	awb_if->pAWB_SetCtWeight = _AWB_SetCtWeight;
	awb_if->pAWB_GetCTCalibParam = _AWB_GetCTCalibParam;
	awb_if->pAWB_SetCTCalibParam = _AWB_SetCTCalibParam;
	awb_if->pAWB_GetUnitCalibGain = _AWB_GetUnitCalibGain;
	awb_if->pAWB_DoUnitCalibration = _AWB_DoUnitCalibration;
	awb_if->pAWB_ApplyUnitCalibration = _AWB_ApplyUnitCalibration;
	awb_if->pAWB_VerifyUnitCalibration = _AWB_VerifyUnitCalibration;
	awb_if->pAWB_GetCTStatistics = _AWB_GetCTStatistics;
	awb_if->pAWB_GetLvColorTempWeight = _AWB_GetLvColorTempWeight;
	awb_if->pAWB_SetLvColorTempWeight = _AWB_SetLvColorTempWeight;
	awb_if->pAWB_GetPreferRRatio = _AWB_GetPreferRRatio;
	awb_if->pAWB_SetPreferRRatio = _AWB_SetPreferRRatio;
	awb_if->pAWB_GetPreferBRatio = _AWB_GetPreferBRatio;
	awb_if->pAWB_SetPreferBRatio = _AWB_SetPreferBRatio;
	awb_if->pAWB_GetWpWeight = _AWB_GetWpWeight;
	awb_if->pAWB_SetWpWeight = _AWB_SetWpWeight;
	awb_if->pAWB_GetDebugInfo = _AWB_GetDebugInfo;
	awb_if->pAWB_SetDebugInfoByItem = _AWB_SetDebugInfoByItem;
	awb_if->pAWB_GetDebugInfoByItem = _AWB_GetDebugInfoByItem;
	awb_if->pAWB_GetParamFromCfg = _AWB_GetParamFromCfg;
	awb_if->pAWB_SetParamToCfg = _AWB_SetParamToCfg;
	awb_if->pAWB_GetDebugLevel = _AWB_GetDebugLevel;
	awb_if->pAWB_SetDebugParam = _AWB_SetDebugParam;
	awb_if->pAWB_TESTPIN = _AWB_TESTPIN;
	awb_if->release = cus_awb_handle_release;
}

u32 cus_awb_handle_init(cam_awb_handle_t **phandle, isp_hal_handle_t *isp_hal, cam_ae_handle_t *ae,
			camsensor_handle_t *sensor)
{
	cus_cam_awb_handle_t *handle = IspSysMalloc(sizeof(*handle));

	memset(handle, 0, sizeof(*handle));
	init_awb_interface(handle);
	*phandle = &handle->awb_if;
	g_camera_status.awb_handle = handle;
	g_camera_status.isp = isp_hal;
	return 0;
}

u32 cus_awb_handle_release(cam_awb_handle_t *handle)
{
	g_camera_status.awb_handle = NULL;
	IspSysFree(handle);
	return 0;
}

static int _AF_SetScene(cam_af_handle_t *handle, AF_SCENE scene)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AF_SetWin(cam_af_handle_t *handle, AF_STAT_WIN win)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AF_GetWin(cam_af_handle_t *handle, AF_STAT_WIN *win)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AF_Enable(cam_af_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AF_Disable(cam_af_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AF_StateMachine(cam_af_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AF_Start(cam_af_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AF_Stop(cam_af_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AF_SetMode(cam_af_handle_t *handle, AF_MODE mode)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AF_SetPos(cam_af_handle_t *handle, int pos, int idx)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AF_GetStatus(cam_af_handle_t *handle, AF_STS *status)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AF_GetState(cam_af_handle_t *handle, AF_SM_STATE *state)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AF_ChangeAE(cam_af_handle_t *handle, cam_ae_handle_t *ae)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AF_ChangeMotor(cam_af_handle_t *handle, cam_af_motor_handle_t *motor)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AF_SetSearchRange(cam_af_handle_t *handle, AF_RANGE range)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static void _AF_TESTPIN(cam_af_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
}

static int _AF_GetFocalLength(cam_af_handle_t *handle, u32 *flen)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AF_SetWinCfg(cam_af_handle_t *handle, AF_WIN_CFG afwin_cfg)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AF_GetWinNum(cam_af_handle_t *handle, unsigned int *num)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static int _AF_Parking(cam_af_handle_t *handle, AF_PARKING_POS pos)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static u32 _AF_GetFValue(cam_af_handle_t *handle)
{
	_NullFuncMessage(__FUNCTION__);
	return 0;
}

static void init_af_interface(cus_cam_af_handle_t *handle)
{
	cam_af_handle_t *af_if = &handle->af_if;

	af_if->pAF_SetScene = _AF_SetScene;
	af_if->pAF_SetWin = _AF_SetWin;
	af_if->pAF_GetWin = _AF_GetWin;
	af_if->pAF_Enable = _AF_Enable;
	af_if->pAF_Disable = _AF_Disable;
	af_if->pAF_StateMachine = _AF_StateMachine;
	af_if->pAF_Start = _AF_Start;
	af_if->pAF_Stop = _AF_Stop;
	af_if->pAF_SetMode = _AF_SetMode;
	af_if->pAF_SetPos = _AF_SetPos;
	af_if->pAF_GetStatus = _AF_GetStatus;
	af_if->pAF_GetState = _AF_GetState;
	af_if->pAF_ChangeAE = _AF_ChangeAE;
	af_if->pAF_ChangeMotor = _AF_ChangeMotor;
	af_if->pAF_SetSearchRange = _AF_SetSearchRange;
	af_if->pAF_TESTPIN = _AF_TESTPIN;
	af_if->pAF_GetFocalLength = _AF_GetFocalLength;
	af_if->pAF_SetWinCfg = _AF_SetWinCfg;
	af_if->pAF_GetWinNum = _AF_GetWinNum;
	af_if->pAF_Parking = _AF_Parking;
	af_if->pAF_GetFValue = _AF_GetFValue;
	af_if->release = cus_af_handle_release;
}

u32 cus_af_handle_init(cam_af_handle_t **phandle, isp_hal_handle_t *isp, camsensor_handle_t *sensor)
{
	cus_cam_af_handle_t *handle = IspSysMalloc(sizeof(*handle));
	cam_af_handle_t *af_if = &handle->af_if;
	ISP_AF_WIN af_win;
	const camsensor_res *pSensorRes;
	int i;

	memset(handle, 0, sizeof(*handle));
	init_af_interface(handle);
	*phandle = af_if;
	g_camera_status.af_handle = handle;
	g_camera_status.isp = isp;
	g_camera_status.sensor = sensor;

	sensor->sen_ctl.sen_GetVideoRes(sensor, &pSensorRes);
	af_win.x_start = (pSensorRes->width - 200) >> 1;
	af_win.x_end = af_win.x_start + 200;
	af_win.y_start = (pSensorRes->height - 200) >> 1;
	af_win.y_end = af_win.y_start + 200;
	for (i = 0; i < AF_WIN_NUM; i++)
		g_camera_status.isp->pHal_AF_SetWins(g_camera_status.isp, af_win, i);
	g_camera_status.isp->pHal_AF_StatsEnable(g_camera_status.isp, TRUE);
	return 0;
}

u32 cus_af_handle_release(cam_af_handle_t *handle)
{
	g_camera_status.af_handle = NULL;
	g_camera_status.isp->pHal_AF_StatsEnable(g_camera_status.isp, FALSE);
	IspSysFree(handle);
	return 0;
}

static int WriteSensorGainSetting(CmdReqStatus status, void *_data)
{
	SensorSetting *data = _data;

	if (status == CMD_REQ_TRIGGER) {
		g_camera_status.sensor->sen_ctl.sen_SetAEGain(g_camera_status.sensor, data->Gain);
		g_camera_status.sensor->sen_ctl.sen_AEStatusNotify(g_camera_status.sensor, 1);
	}
	IspSysFree(data);
	return 0;
}

static int WriteSensorShutterSetting(CmdReqStatus status, void *_data)
{
	SensorSetting *data = _data;

	if (status == CMD_REQ_TRIGGER) {
		g_camera_status.sensor->sen_ctl.sen_SetAEUSecs(g_camera_status.sensor, data->Shutter / 1000);
		g_camera_status.sensor->sen_ctl.sen_AEStatusNotify(g_camera_status.sensor, 1);
	}
	IspSysFree(data);
	return 0;
}

static int ApplySensorGainSetting(CmdReqStatus status, void *_data)
{
	SensorSetting *data = _data;

	if (status == CMD_REQ_TRIGGER)
		g_camera_status.ae_handle->sensor_gain = data->Gain;
	IspSysFree(data);
	return 0;
}

static int ApplySensorShutterSetting(CmdReqStatus status, void *_data)
{
	SensorSetting *data = _data;

	if (status == CMD_REQ_TRIGGER)
		g_camera_status.ae_handle->sensor_shutter = data->Shutter;
	IspSysFree(data);
	return 0;
}

static int WriteISPGain(CmdReqStatus status, void *_data)
{
	IspGain *data = _data;

	if (status == CMD_REQ_TRIGGER)
		g_camera_status.isp->pHal_AE_SetISPDigitalGain(g_camera_status.isp, data->Gain);
	IspSysFree(data);
	return 0;
}

static int ApplyISPGain(CmdReqStatus status, void *_data)
{
	IspGain *data = _data;

	if (status == CMD_REQ_TRIGGER)
		g_camera_status.ae_handle->isp_gain = data->Gain;
	IspSysFree(data);
	return 0;
}

static int ProcAE(ISP_AE_INTERFACE *ae, ISP_AE_INFO *ae_info, ISP_AWB_INFO *awb_info)
{
	ISP_AE_RESULT result = { 0 };
	int gain_delay;
	int shutter_delay;

	if (ae->run) {
		ae->run(ae->pdata, ae_info, &result);
		gain_delay = g_camera_status.sensor->cus_sensor_handle->ae_gain_delay;
		shutter_delay = g_camera_status.sensor->cus_sensor_handle->ae_shutter_delay;

		if (result.Change) {
			IspGain *isp;
			SensorSetting *sen;

			isp = IspSysMalloc(8);
			isp->Gain = result.IspGain;
			cmd_list_put(&g_camera_status.cmd_list, get_global_fcount() + shutter_delay - 1,
				     WriteISPGain, isp);

			sen = IspSysMalloc(8);
			sen->Gain = result.SensorGain;
			sen->Shutter = result.Shutter;
			cmd_list_put(&g_camera_status.cmd_list, get_global_fcount() + (shutter_delay - gain_delay),
				     WriteSensorGainSetting, sen);

			sen = IspSysMalloc(8);
			sen->Gain = result.SensorGain;
			sen->Shutter = result.Shutter;
			cmd_list_put(&g_camera_status.cmd_list, get_global_fcount(),
				     WriteSensorShutterSetting, sen);

			isp = IspSysMalloc(8);
			isp->Gain = result.IspGain;
			cmd_list_put(&g_camera_status.cmd_list, get_global_fcount() + shutter_delay + 1,
				     ApplyISPGain, isp);

			sen = IspSysMalloc(8);
			sen->Gain = result.SensorGain;
			sen->Shutter = result.Shutter;
			cmd_list_put(&g_camera_status.cmd_list, get_global_fcount() + shutter_delay + 1,
				     ApplySensorShutterSetting, sen);

			sen = IspSysMalloc(8);
			sen->Gain = result.SensorGain;
			sen->Shutter = result.Shutter;
			cmd_list_put(&g_camera_status.cmd_list, get_global_fcount() + shutter_delay + 1,
				     ApplySensorGainSetting, sen);
			return 0;
		}
	}
	return -1;
}

static int ProcAWB(ISP_AWB_INTERFACE *awb, ISP_AE_INFO *ae_info, ISP_AWB_INFO *awb_info)
{
	ISP_AWB_RESULT result;

	result.Change = 0;
	if (awb->run) {
		awb->run(awb->pdata, awb_info, ae_info, &result);
		if (result.Change) {
			MWB_GAIN sAwbGain;

			g_camera_status.awb_handle->awb_if.sCurIspGain.Rgain = result.R_gain;
			g_camera_status.awb_handle->awb_if.sCurIspGain.Grgain = result.G_gain;
			g_camera_status.awb_handle->awb_if.sCurIspGain.Gbgain = result.G_gain;
			g_camera_status.awb_handle->awb_if.sCurIspGain.Bgain = result.B_gain;
			g_camera_status.awb_handle->awb_if.u2ColorTemp = result.ColorTmp;

			sAwbGain.u2Rgain = result.R_gain;
			sAwbGain.u2Grgain = result.G_gain;
			sAwbGain.u2Gbgain = result.G_gain;
			sAwbGain.u2Bgain = result.B_gain;
			g_camera_status.awb_handle->awb_if.pAWB_SetAllGain(&g_camera_status.awb_handle->awb_if, sAwbGain);
			return 0;
		}
	}
	return -1;
}

static int ProcAF(ISP_AF_INTERFACE *af, ISP_AF_INFO *af_info)
{
	ISP_AF_RESULT result;

	result.Change = 0;
	if (af->run)
		af->run(af->pdata, af_info, &result);
	return 0;
}

static int FrameStartProc(void *data)
{
	ISP_AE_INFO ae_info __attribute__((aligned(4)));
	ISP_AWB_INFO awb_info __attribute__((aligned(4)));
	ISP_AF_INFO af_info __attribute__((aligned(4)));

	UpdateGlobalInfo();
	cmd_list_proc(&g_camera_status.cmd_list);

	g_camera_status.isp->pHal_AE_GetStatsPtr(g_camera_status.isp, (void *)&ae_info.avgs,
						 (void *)&ae_info.AvgBlkX, (void *)&ae_info.AvgBlkY);
	g_camera_status.isp->pHal_HISTO_GetStatsPtr(g_camera_status.isp, (void *)&ae_info.hist1, 0);
	g_camera_status.isp->pHal_HISTO_GetStatsPtr(g_camera_status.isp, (void *)&ae_info.hist2, 1);
	if (g_camera_status.ae_handle) {
		ae_info.IspGain = g_camera_status.ae_handle->isp_gain;
		ae_info.SensorGain = g_camera_status.ae_handle->sensor_gain;
		ae_info.Shutter = g_camera_status.ae_handle->sensor_shutter;
	} else {
		ae_info.IspGain = 0x400;
		ae_info.SensorGain = 0x400;
		ae_info.Shutter = 0;
	}
	if (g_camera_status.ae_handle)
		ProcAE(&g_camera_status.ae, &ae_info, NULL);
	cmd_list_proc(&g_camera_status.cmd_list);

	if (g_camera_status.isp->pHal_AWB_GetStatsPtr(g_camera_status.isp, (void *)&awb_info.avgs,
						      (void *)&awb_info.AvgBlkX, (void *)&awb_info.AvgBlkY) == 0 &&
	    g_camera_status.awb_handle)
		ProcAWB(&g_camera_status.awb, &ae_info, &awb_info);
	cmd_list_proc(&g_camera_status.cmd_list);

	if (g_camera_status.af_handle) {
		g_camera_status.isp->pHal_AF_GetStats(g_camera_status.isp, (void *)&af_info.af_stats, 0);
		ProcAF(&g_camera_status.af, &af_info);
	}
	return 0;
}

int ISP_AeLibRegInterface(ISP_AE_INTERFACE *ae)
{
	memcpy(&g_camera_status.ae, ae, sizeof(*ae));
	return 0;
}

int ISP_AwbLibRegInterface(ISP_AWB_INTERFACE *awb)
{
	memcpy(&g_camera_status.awb, awb, sizeof(*awb));
	return 0;
}

int ISP_AfLibRegInterface(ISP_AF_INTERFACE *af)
{
	memcpy(&g_camera_status.af, af, sizeof(*af));
	return 0;
}

static bool started;

int cus_3a_algo_start(void)
{
	g_camera_status_init();
	if (g_camera_status.isp)
		g_camera_status.isp->pHal_RegCallback(g_camera_status.isp, ISP_CB_VS, ISP_CB_FUNC,
						      FrameStartProc, &g_camera_status);
	started = TRUE;
	return 0;
}

int cus_3a_algo_stop(void)
{
	/* A failed open stops what never started: no list yet, and the ISP handle is that of the last open. */
	if (!started)
		return 0;
	started = FALSE;
	if (g_camera_status.isp)
		g_camera_status.isp->pHal_UnRegCallback(g_camera_status.isp, ISP_CB_VS, FrameStartProc);
	g_camera_status_uninit();
	cmd_list_free(&g_camera_status.cmd_list);
	return 0;
}

int AE_Init(void *pdata, ISP_AE_INIT_PARAM *init_state)
{
	return 0;
}

/* A demonstration: brings the average of the middle of the picture to 80. */
void AE_Run(void *pdata, const ISP_AE_INFO *info, ISP_AE_RESULT *result)
{
	static u32 count;
	int avg_y;
	int x, y;

	if (count % 4 == 0) {
		avg_y = 0;
		for (y = 30; y < 60; y++)
			for (x = 32; x < 96; x++)
				avg_y += info->avgs[y * _3A_ROW + x].y;
		avg_y /= 64 * 30;

		if (80 - avg_y > 10) {
			result->Shutter = info->Shutter + info->Shutter / 10;
			result->SensorGain = info->SensorGain;
			result->IspGain = info->IspGain;
			result->Change = 1;
		} else if (80 - avg_y < 10) {
			result->Shutter = info->Shutter - info->Shutter / 10;
			result->SensorGain = info->SensorGain;
			result->IspGain = info->IspGain;
			result->Change = 1;
		}
	}
	count++;
}

void AE_Release(void *pdata)
{
}

int AE_Ctrl(void *pdata, ISP_AE_CTRL_CMD cmd, void *param)
{
	return 0;
}

int AF_Init(void *pdata, ISP_AF_INIT_PARAM *param)
{
	param->af_stats_win[0].start_x = 458;
	param->af_stats_win[0].start_y = 418;
	param->af_stats_win[0].end_x = 566;
	param->af_stats_win[0].end_y = 606;
	return 0;
}

void AF_Run(void *pdata, const ISP_AF_INFO *af_info, ISP_AF_RESULT *result)
{
	static u32 count;

	if (count % 10 == 0) {
		printf("AF Run.:%d\n", count);
		printf("af_info.af_stats.iir_1[0]:%x\n", (u32)af_info->af_stats.iir_1[0]);
		printf("af_info.af_stats.iir_1[1]:%x\n", (u32)af_info->af_stats.iir_1[1]);
		printf("af_info.af_stats.iir_1[5]:%x\n", (u32)af_info->af_stats.iir_1[5]);
		printf("af_info.af_stats.iir_1[9]:%x\n", (u32)af_info->af_stats.iir_1[9]);
		printf("af_info.af_stats.iir_2[0]:%x\n", (u32)af_info->af_stats.iir_2[0]);
		printf("af_info.af_stats.iir_2[1]:%x\n", (u32)af_info->af_stats.iir_2[1]);
		printf("af_info.af_stats.iir_2[5]:%x\n", (u32)af_info->af_stats.iir_2[5]);
		printf("af_info.af_stats.iir_2[9]:%x\n", (u32)af_info->af_stats.iir_2[9]);
		printf("af_info.af_stats.luma[0]:%x\n", (u32)af_info->af_stats.luma[0]);
		printf("af_info.af_stats.luma[1]:%x\n", (u32)af_info->af_stats.luma[1]);
		printf("af_info.af_stats.luma[5]:%x\n", (u32)af_info->af_stats.luma[5]);
		printf("af_info.af_stats.luma[9]:%x\n", (u32)af_info->af_stats.luma[9]);
		printf("af_info.af_stats.FIR_v[0]:%x\n", (u32)af_info->af_stats.FIR_v[0]);
		printf("af_info.af_stats.FIR_v[1]:%x\n", (u32)af_info->af_stats.FIR_v[1]);
		printf("af_info.af_stats.FIR_v[5]:%x\n", (u32)af_info->af_stats.FIR_v[5]);
		printf("af_info.af_stats.FIR_v[9]:%x\n", (u32)af_info->af_stats.FIR_v[9]);
		printf("af_info.af_stats.FIR_h[0]:%x\n", (u32)af_info->af_stats.FIR_h[0]);
		printf("af_info.af_stats.FIR_h[1]:%x\n", (u32)af_info->af_stats.FIR_h[1]);
		printf("af_info.af_stats.FIR_h[5]:%x\n", (u32)af_info->af_stats.FIR_h[5]);
		printf("af_info.af_stats.FIR_h[9]:%x\n", (u32)af_info->af_stats.FIR_h[9]);
	}
	count++;
}

void AF_Release(void *pdata)
{
	printf("AF Release.\n");
}

int AF_Ctrl(void *pdata, ISP_AF_CTRL_CMD cmd, void *param)
{
	return 0;
}

int AWB_Init(void *pdata)
{
	return 0;
}

void AWB_Run(void *pdata, const ISP_AWB_INFO *awb_info, const ISP_AE_INFO *ae_info,
	     ISP_AWB_RESULT *result)
{
	static u32 count;

	if (count % 30 == 0) {
		result->R_gain = 1024;
		result->G_gain = 1024;
		result->B_gain = 1024;
		result->ColorTmp = 6000;
		result->Change = 1;
	}
	count++;
}

void AWB_Release(void *pdata)
{
}

int AWB_Ctrl(void *pdata, ISP_AWB_CTRL_CMD cmd, void *param)
{
	return 0;
}

/* Registers the demonstration algorithms. */
void Test3A(void)
{
	ISP_AE_INTERFACE tmp_ae_if = {
		.pdata = NULL,
		.init = AE_Init,
		.release = AE_Release,
		.run = AE_Run,
		.ctrl = AE_Ctrl,
	};
	ISP_AWB_INTERFACE tmp_awb_if = {
		.pdata = NULL,
		.init = AWB_Init,
		.release = AWB_Release,
		.run = AWB_Run,
		.ctrl = AWB_Ctrl,
	};
	ISP_AF_INTERFACE tmp_af_if = {
		.pdata = NULL,
		.init = AF_Init,
		.release = AF_Release,
		.run = AF_Run,
		.ctrl = AF_Ctrl,
	};

	MS_ISP_AeLibRegInterface(&tmp_ae_if);
	MS_ISP_AwbLibRegInterface(&tmp_awb_if);
	MS_ISP_AfLibRegInterface(&tmp_af_if);
}
