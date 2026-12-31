#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include "isp_log.h"
#include "isp_sys_api.h"
#include "drv_ms_camera_sensor.h"
#include "drv_cam_autoexposure.h"
#include "drv_cam_autofocus.h"

#define HIST_NUM 1024
#define FVALUE_MAX 0x40000000
#define FVALUE_OK 4096
#define SAMPLE_DISTANCE 7

typedef enum {
	CLIMB_UP = 0,
	CLIMB_DOWN = 1,
	CLIMB_NOT_RELIABLE = 2,
} CLIMB_STATUS;

typedef enum {
	OUT_RANGE = 0,
	IN_RANGE = 1,
} RANGE_STATUS;

static cam_af_handle_t *singleton;
static pthread_mutex_t gOpenCloseBarrier = PTHREAD_MUTEX_INITIALIZER;

int AF_FindPolyMax(cam_af_handle_t *handle);
int AF_QuitelyMoveToTarget(cam_af_handle_t *handle, int orig, int dest);
void AF_GetSearchRange(cam_af_handle_t *handle, int *min, int *max);
void AF_ClearMaxData(cam_af_handle_t *handle);

static int pAF_SetWinCfg(cam_af_handle_t *handle, AF_WIN_CFG afwin_cfg)
{
	handle->afwin_cfg.nPERCENT_W_AUTO = afwin_cfg.nPERCENT_W_AUTO;
	handle->afwin_cfg.nPERCENT_H_AUTO = afwin_cfg.nPERCENT_H_AUTO;
	handle->afwin_cfg.nPERCENT_W_LAND = afwin_cfg.nPERCENT_W_LAND;
	handle->afwin_cfg.nPERCENT_H_LAND = afwin_cfg.nPERCENT_H_LAND;
	handle->afwin_cfg.nPERCENT_W_PORT = afwin_cfg.nPERCENT_W_PORT;
	handle->afwin_cfg.nPERCENT_H_PORT = afwin_cfg.nPERCENT_H_PORT;
	handle->afwin_cfg.nPERCENT_W_SUNSET = afwin_cfg.nPERCENT_W_SUNSET;
	handle->afwin_cfg.nPERCENT_H_SUNSET = afwin_cfg.nPERCENT_H_SUNSET;
	return 0;
}

static int pAF_GetWinNum(cam_af_handle_t *handle, unsigned int *num)
{
	if (handle->sensor && handle->sensor->isp_type == CAMSENSOR_ISP_SOC) {
		*num = 1;
		return 0;
	} else {
		volatile int tmp = 1;

		handle->isp->pHal_AF_GetNumWins(handle->isp, &tmp);
		if (tmp > 0) {
			*num = tmp;
			return 0;
		}
		*num = 0;
		return -1;
	}
}

static int pAF_SetScene(cam_af_handle_t *handle, AF_SCENE scene)
{
	if (handle->sensor && handle->sensor->isp_type == CAMSENSOR_ISP_SOC) {
		if (handle->sensor->sen_ctl.senTbl_SetAFSceneMode)
			return handle->sensor->sen_ctl.senTbl_SetAFSceneMode(handle->sensor,
									     (CUS_AF_SCENE)scene);
		ISP_ERR("[%s] Not implemented\n", __FUNCTION__);
		return -1;
	}

	handle->scene = scene;
	switch (scene) {
	case AF_SCENE_NORMAL:
		handle->win_percent.Width = handle->afwin_cfg.nPERCENT_W_AUTO;
		handle->win_percent.Height = handle->afwin_cfg.nPERCENT_H_AUTO;
		break;
	case AF_SCENE_LANDSCAPE:
		handle->win_percent.Width = handle->afwin_cfg.nPERCENT_W_LAND;
		handle->win_percent.Height = handle->afwin_cfg.nPERCENT_H_LAND;
		break;
	case AF_SCENE_PORTRAIT:
		handle->win_percent.Width = handle->afwin_cfg.nPERCENT_W_PORT;
		handle->win_percent.Height = handle->afwin_cfg.nPERCENT_H_PORT;
		break;
	case AF_SCENE_SUNSET:
		handle->win_percent.Width = handle->afwin_cfg.nPERCENT_W_SUNSET;
		handle->win_percent.Height = handle->afwin_cfg.nPERCENT_H_SUNSET;
		break;
	case AF_SCENE_NIGHT:
		handle->win_percent.Width = handle->afwin_cfg.nPERCENT_W_NIGHT;
		handle->win_percent.Height = handle->afwin_cfg.nPERCENT_H_NIGHT;
		break;
	default:
		handle->win_percent.Width = 128;
		handle->win_percent.Height = 128;
		break;
	}
	ISP_VERBOSE("[%s,%d] scene=%d, nPercent_W=%d, nPercent_H=%d\n", __FUNCTION__, __LINE__,
		    scene, handle->win_percent.Width, handle->win_percent.Height);

	if (scene == AF_SCENE_MACRO) {
		handle->CurSearchRange.min = handle->motor_info.macro.tele;
		handle->CurSearchRange.max = handle->motor_info.macro.wide;
	} else {
		handle->CurSearchRange.min = handle->motor_info.normal.tele;
		handle->CurSearchRange.max = handle->motor_info.normal.wide;
	}
	return 0;
}

static int pAF_Enable(cam_af_handle_t *handle)
{
	if (handle->sensor && handle->sensor->isp_type == CAMSENSOR_ISP_SOC) {
		if (handle->sensor->sen_ctl.senTbl_AFEnable)
			return handle->sensor->sen_ctl.senTbl_AFEnable(handle->sensor, 1);
		ISP_ERR("[%s] Not implemented\n", __FUNCTION__);
		return -1;
	}
	return 0;
}

static int pAF_Disable(cam_af_handle_t *handle)
{
	if (handle->sensor && handle->sensor->isp_type == CAMSENSOR_ISP_SOC) {
		if (handle->sensor->sen_ctl.senTbl_AFEnable)
			return handle->sensor->sen_ctl.senTbl_AFEnable(handle->sensor, 0);
	} else if (handle->motor) {
		return handle->motor->pAFMotor_PowerDown(handle->motor);
	}
	return 0;
}

static int pAF_Start(cam_af_handle_t *handle)
{
	ISP_VERBOSE("[%s:%d] AF [start] mode=%d\n", __FUNCTION__, __LINE__, handle->mode);
	if (handle->sensor && handle->sensor->isp_type == CAMSENSOR_ISP_SOC) {
		ISP_VERBOSE("[%s:%d] CAMSENSOR_ISP_SOC\n", __FUNCTION__, __LINE__);
		if (handle->sensor->sen_ctl.senTbl_SetAFStart)
			return handle->sensor->sen_ctl.senTbl_SetAFStart(handle->sensor);
		ISP_ERR("[%s] Not implemented\n", __FUNCTION__);
		return -1;
	}

	handle->isp->pHal_WaitVStartSR(handle->isp, 66);
	handle->isp->pHal_WaitVStartSR(handle->isp, 66);
	handle->isp->pHal_WaitVStartSR(handle->isp, 66);
	handle->status = AF_STS_BUSY;
	handle->user_op = AF_SM_RUN;
	return 0;
}

static int pAF_Stop(cam_af_handle_t *handle)
{
	ISP_VERBOSE("[%s:%d] AF [stop]\n", __FUNCTION__, __LINE__);
	if (handle->sensor && handle->sensor->isp_type == CAMSENSOR_ISP_SOC) {
		if (handle->sensor->sen_ctl.senTbl_SetAFStop)
			return handle->sensor->sen_ctl.senTbl_SetAFStop(handle->sensor);
		ISP_ERR("[%s] Not implemented\n", __FUNCTION__);
		return -1;
	}
	handle->status = AF_STS_IDLE;
	handle->user_op = AF_SM_STOP;
	return 0;
}

static int pAF_SetSearchRange(cam_af_handle_t *handle, AF_RANGE range)
{
	ISP_VERBOSE("[%s]\n", __FUNCTION__);
	if (handle->sensor && handle->sensor->isp_type == CAMSENSOR_ISP_SOC) {
		ISP_VERBOSE("[%s:%d] SOC \n", __FUNCTION__, __LINE__);
		if (handle->sensor->sen_ctl.senTbl_SetAFRange)
			return handle->sensor->sen_ctl.senTbl_SetAFRange(handle->sensor, range);
		ISP_ERR("[%s] Not implemented\n", __FUNCTION__);
		return -1;
	}

	handle->CurRange = range;
	if (range == AF_RANGE_MACRO) {
		handle->CurSearchRange.min = handle->motor_info.macro.tele;
		handle->CurSearchRange.max = handle->motor_info.macro.wide;
	} else {
		handle->CurSearchRange.min = handle->motor_info.normal.tele;
		handle->CurSearchRange.max = handle->motor_info.normal.wide;
	}
	return 0;
}

static int pAF_SetMode(cam_af_handle_t *handle, AF_MODE mode)
{
	if (handle->sensor && handle->sensor->isp_type == CAMSENSOR_ISP_SOC) {
		ISP_VERBOSE("[%s:%d] SOC \n", __FUNCTION__, __LINE__);
		if (handle->sensor->sen_ctl.senTbl_SetAFMode)
			return handle->sensor->sen_ctl.senTbl_SetAFMode(handle->sensor, mode);
		ISP_ERR("[%s] Not implemented\n", __FUNCTION__);
		return -1;
	}
	handle->mode = mode;
	return 0;
}

static int pAF_GetStatus(cam_af_handle_t *handle, AF_STS *status)
{
	if (handle->sensor && handle->sensor->isp_type == CAMSENSOR_ISP_SOC) {
		if (handle->sensor->sen_ctl.senTbl_GetAFStatus) {
			ISP_VERBOSE("[%s] SOC case\n", __FUNCTION__);
			if (handle->sensor->sen_ctl.senTbl_GetAFStatus)
				return handle->sensor->sen_ctl.senTbl_GetAFStatus(handle->sensor,
										  (u32 *)status);
		} else {
			ISP_ERR("[%s] Not implemented\n", __FUNCTION__);
			return -1;
		}
	} else {
		ISP_VERBOSE("[%s] AF status=%d\n", __FUNCTION__, handle->status);
		*status = handle->status;
	}
	return 0;
}

static int pAF_GetState(cam_af_handle_t *handle, AF_SM_STATE *state)
{
	return 0;
}

static int pAF_ChangeAE(cam_af_handle_t *handle, cam_ae_handle_t *ae)
{
	return 0;
}

static int pAF_ChangeMotor(cam_af_handle_t *handle, cam_af_motor_handle_t *motor)
{
	return 0;
}

static u32 pAF_GetFValue(cam_af_handle_t *handle)
{
	return 0;
}

static int pAF_GetWin(cam_af_handle_t *handle, AF_STAT_WIN *win)
{
	return 0;
}

static int pAF_SetWin(cam_af_handle_t *handle, AF_STAT_WIN win)
{
	return 0;
}

static int pAF_GetFocalLength(cam_af_handle_t *handle, u32 *flen)
{
	if (handle->sensor && handle->sensor->isp_type == CAMSENSOR_ISP_SOC) {
		if (handle->sensor->sen_ctl.senTbl_GetAFFocalLength)
			return handle->sensor->sen_ctl.senTbl_GetAFFocalLength(handle->sensor, flen);
		ISP_ERR("[%s] Not implemented\n", __FUNCTION__);
		return -1;
	}
	return 0;
}

static int pAF_Parking(cam_af_handle_t *handle, AF_PARKING_POS pos)
{
	if (handle->sensor && handle->sensor->isp_type == CAMSENSOR_ISP_SOC)
		return 0;

	if (pos == PARKING_POS_TELE)
		handle->CurPos = AF_QuitelyMoveToTarget(handle, handle->CurPos,
							handle->CurSearchRange.min + 1);
	else
		handle->CurPos = AF_QuitelyMoveToTarget(handle, handle->CurPos,
							handle->CurSearchRange.max - 1);
	return 0;
}

void AF_SwitchDir(int *val)
{
	*val = -*val;
}

void AF_FindMaxDir(cam_af_handle_t *handle)
{
	handle->algo_params.dir = handle->CurPos < handle->algo_params.max_avgFValuePos ? 1 : -1;
}

void AF_PrepareToPeak(cam_af_handle_t *handle)
{
	int nPosMaxLimit;
	int nPosMinLimit;

	handle->algo_params.peak_pos = AF_FindPolyMax(handle);
	handle->algo_params.max_avgFValuePos = handle->algo_params.peak_pos;
	AF_GetSearchRange(handle, &nPosMinLimit, &nPosMaxLimit);
	if (handle->algo_params.dir > 0)
		handle->CurPos = AF_QuitelyMoveToTarget(handle, handle->CurPos, nPosMinLimit + 1);
	else
		handle->CurPos = AF_QuitelyMoveToTarget(handle, handle->CurPos, nPosMaxLimit - 1);
	AF_FindMaxDir(handle);
	handle->algo_params.target_pos = handle->algo_params.max_avgFValuePos;
	handle->algo_params.target_fvalue = handle->algo_params.max_avgFValue;
	AF_ClearMaxData(handle);
	ISP_VERBOSE("[%s] Cur %d, target %d, dir %d, max/min %d,%d\n", __FUNCTION__, handle->CurPos,
		    handle->algo_params.target_pos, handle->algo_params.dir, nPosMaxLimit,
		    nPosMinLimit);
}

void AF_FillFValue(cam_af_handle_t *handle)
{
	u64 sum = 0;
	int i;

	for (i = 0; i < handle->numWin; i++)
		sum += handle->FValues[i];
	handle->algo_params.avgPrevPos = handle->algo_params.avgPos;
	handle->algo_params.avgPrevFValue = handle->algo_params.avgFValue;
	handle->algo_params.avgPos = handle->CurPos;
	handle->algo_params.avgFValue = handle->numWin > 0 ? sum / handle->numWin : 0;
	if (handle->CurPos < HIST_NUM)
		handle->algo_params.Hist[handle->CurPos] = handle->algo_params.avgFValue;
	for (i = 0; i < handle->numWin; i++) {
		handle->algo_params.PrevPos[i] = handle->algo_params.CurPos[i];
		handle->algo_params.CurPos[i].FValue = handle->FValues[i];
		handle->algo_params.CurPos[i].Pos = handle->CurPos;
	}
}

void AF_RecordMax(cam_af_handle_t *handle)
{
	int i;

	for (i = 0; i < handle->numWin; i++) {
		if (handle->algo_params.CurPos[i].FValue > handle->algo_params.Max[i].FValue ||
		    handle->algo_params.Max[i].Pos == handle->algo_params.CurPos[i].Pos) {
			handle->algo_params.Max[i].FValue = handle->algo_params.CurPos[i].FValue;
			handle->algo_params.Max[i].Pos = handle->algo_params.CurPos[i].Pos;
		}
	}

	if (handle->mode == AF_SINGLE) {
		if (handle->algo_params.avgFValue > handle->algo_params.max_avgFValue ||
		    handle->algo_params.max_avgFValuePos == handle->CurPos) {
			handle->algo_params.max_avgFValue = handle->algo_params.avgFValue;
			handle->algo_params.max_avgFValuePos = handle->CurPos;
		}
		if (handle->algo_params.avgFValue < handle->algo_params.min_avgFValue ||
		    handle->algo_params.min_avgFValuePos == handle->CurPos) {
			handle->algo_params.min_avgFValue = handle->algo_params.avgFValue;
			handle->algo_params.min_avgFValuePos = handle->CurPos;
		}
		if (handle->algo_params.target_fvalue <
		    handle->algo_params.Max[handle->algo_params.MaxofWins].FValue)
			handle->algo_params.target_fvalue =
				handle->algo_params.Max[handle->algo_params.MaxofWins].FValue;
	} else if (handle->algo_params.c_af_state == C_AF_CHECKPEAK) {
		ISP_VERBOSE("[%s] prevMaxFV/CurFV %d/%d\n", __FUNCTION__,
			    handle->algo_params.avgPrevFValue, handle->algo_params.avgFValue);
		handle->algo_params.max_avgFValue = handle->algo_params.avgFValue;
		handle->algo_params.max_avgFValuePos = handle->CurPos;
	} else if (handle->algo_params.c_af_state != C_AF_MONITORING) {
		if (handle->algo_params.avgFValue > handle->algo_params.max_avgFValue) {
			handle->algo_params.max_avgFValue = handle->algo_params.avgFValue;
			handle->algo_params.max_avgFValuePos = handle->CurPos;
		}
		if (handle->algo_params.avgFValue < handle->algo_params.min_avgFValue) {
			handle->algo_params.min_avgFValue = handle->algo_params.avgFValue;
			handle->algo_params.min_avgFValuePos = handle->CurPos;
		}
	}
}

void AF_GetMaxofWins(cam_af_handle_t *handle)
{
	int i;
	int fvalue = 0;

	for (i = 0; i < handle->numWin; i++) {
		if (handle->algo_params.Max[i].FValue > fvalue) {
			handle->algo_params.MaxofWins = i;
			fvalue = handle->algo_params.Max[i].FValue;
			handle->algo_params.PosofMaxofWins = handle->algo_params.Max[i].Pos;
		}
	}

	if (handle->algo_params.avgFValue > handle->algo_params.judge_max_fvalue) {
		handle->algo_params.judge_max_fvalue = handle->algo_params.avgFValue;
		handle->algo_params.judge_max_pos = handle->CurPos;
	}
	if (handle->algo_params.avgFValue < handle->algo_params.judge_min_fvalue) {
		handle->algo_params.judge_min_fvalue = handle->algo_params.avgFValue;
		handle->algo_params.judge_min_pos = handle->CurPos;
	}
}

RANGE_STATUS AF_CheckRange(cam_af_handle_t *handle, int dir, int max, int min)
{
	int target = handle->CurPos;

	if ((target >= max && dir > 0) || (target <= min && dir < 0))
		return OUT_RANGE;
	return IN_RANGE;
}

/* The step is larger at the far end of the range than at the near one. */
void AF_GetStep(cam_af_handle_t *handle)
{
	int dist;
	int tele_div;
	int wide_div;
	int tele_pos;
	int wide_pos;
	int cur_pos;
	int tele;
	int wide;

	if (handle->mode == AF_SINGLE) {
		switch (handle->algo_params.s_af_state) {
		case S_AF_INIT:
		case S_AF_JUDGE_DIR:
		case S_AF_IDLE:
			tele_div = 24;
			wide_div = 16;
			break;
		case S_AF_CLIMB_P1:
			tele_div = 8;
			wide_div = 6;
			break;
		case S_AF_CLIMB_P2:
			tele_div = 32;
			wide_div = 8;
			break;
		case S_AF_MOVE_PEAK:
			tele_div = 48;
			wide_div = 24;
			break;
		default:
			tele_div = 1;
			wide_div = 1;
			break;
		}
	} else if (handle->mode == AF_CONTINUOUS) {
		switch (handle->algo_params.c_af_state) {
		case C_AF_INIT:
		case C_AF_MONITORING:
		case C_AF_IDLE:
		default:
			wide_div = 16;
			tele_div = 24;
			break;
		case C_AF_FIND_PEAK:
			wide_div = 6;
			tele_div = 10;
			break;
		case C_AF_TRACKING:
		case C_AF_CHECKPEAK:
			wide_div = 24;
			tele_div = 48;
			break;
		}
	} else {
		tele_div = 1;
		wide_div = 1;
	}

	tele_pos = handle->CurSearchRange.min;
	wide_pos = handle->CurSearchRange.max;
	dist = abs(wide_pos - tele_pos);
	cur_pos = handle->CurPos;
	wide = dist / wide_div;
	tele = dist / tele_div;
	wide = wide == 0 ? 64 : wide;
	tele = tele == 0 ? 8 : tele;

	if (dist) {
		handle->algo_params.cur_step =
			tele + (wide_pos - cur_pos) * (wide - tele) / (wide_pos - tele_pos);
		if (handle->algo_params.cur_step >= handle->motor_info.step_spec.step15ms)
			handle->algo_params.cur_step = handle->motor_info.step_spec.step15ms;
	} else {
		ISP_ERR("[%s] max/min pos should not the same %d\n", __FUNCTION__, tele_pos);
		handle->algo_params.cur_step = 1;
	}
}

void AF_GetSearchRange(cam_af_handle_t *handle, int *min, int *max)
{
	int dist = abs(handle->CurSearchRange.max - handle->CurSearchRange.min);
	int step = dist / 48;

	if (handle->mode == AF_SINGLE) {
		switch (handle->algo_params.s_af_state) {
		case S_AF_INIT:
		case S_AF_JUDGE_DIR:
		case S_AF_CLIMB_P1:
		case S_AF_IDLE:
			*min = handle->CurSearchRange.min;
			*max = handle->CurSearchRange.max;
			break;
		case S_AF_CLIMB_P2:
			*min = handle->algo_params.peak_pos - step * 4;
			*max = handle->algo_params.peak_pos + step * 4;
			break;
		case S_AF_MOVE_PEAK:
			*min = handle->algo_params.peak_pos - step * 2;
			*max = handle->algo_params.peak_pos + step * 2;
			break;
		}
	} else if (handle->mode == AF_CONTINUOUS) {
		switch (handle->algo_params.c_af_state) {
		case C_AF_INIT:
		case C_AF_FIND_PEAK:
		case C_AF_MONITORING:
		case C_AF_IDLE:
			*min = handle->CurSearchRange.min;
			*max = handle->CurSearchRange.max;
			break;
		case C_AF_TRACKING:
		case C_AF_CHECKPEAK:
			*min = handle->algo_params.peak_pos - step * 3;
			*max = handle->algo_params.peak_pos + step * 3;
			break;
		}
	}
	if (*max > handle->CurSearchRange.max)
		*max = handle->CurSearchRange.max;
	if (*min < handle->CurSearchRange.min)
		*min = handle->CurSearchRange.min;
}

CLIMB_STATUS AF_CheckClimbStatus(cam_af_handle_t *handle)
{
	u64 prev = handle->algo_params.avgPrevFValue;
	u64 target = handle->algo_params.target_fvalue;
	u64 max = handle->algo_params.max_avgFValue;
	int up_percent = 100 + handle->algo_params.up_fvalue_thd;
	int down_percent = 100 + handle->algo_params.down_fvalue_thd;
	int up_thd = prev * up_percent / 100;
	int down_thd = prev * down_percent / 100;
	int cur;

	if (handle->mode == AF_SINGLE) {
		switch (handle->algo_params.s_af_state) {
		case S_AF_CLIMB_P1:
		case S_AF_CLIMB_P2:
			up_thd = (prev * up_percent + prev * 900) / 1000;
			down_thd = (prev * down_percent + prev * 900) / 1000;
			break;
		case S_AF_MOVE_PEAK:
			up_thd = target * 1001 / 1000;
			down_thd = up_thd;
			break;
		default:
			up_thd = prev * 1001 / 1000;
			down_thd = prev * 999 / 1000;
			break;
		}
	} else if (handle->mode == AF_CONTINUOUS) {
		switch (handle->algo_params.c_af_state) {
		case C_AF_MONITORING:
			up_thd = max * 1001 / 1000;
			down_thd = max * 999 / 1000;
			break;
		case C_AF_TRACKING:
		case C_AF_CHECKPEAK:
			up_thd = (prev * up_percent + prev * 900) / 1000;
			down_thd = (prev * down_percent + prev * 900) / 1000;
			break;
		case C_AF_FIND_PEAK:
			up_thd = (prev * up_percent + prev * 900) / 1000;
			down_thd = (prev * down_percent + prev * 900) / 1000;
			break;
		default:
			break;
		}
	}

	cur = handle->algo_params.avgFValue;
	ISP_VERBOSE("[%s] pos/cur/up_thd/down_thd  %d, %d, %d, %d, @@ %s @@\n", __FUNCTION__,
		    handle->CurPos, cur, up_thd, down_thd,
		    cur < down_thd ? "CLIMB_DOWN" :
		    cur > up_thd ? "CLIMB_UP" : "CLIMB_NOT_RELIABLE");
	if (cur < down_thd)
		return CLIMB_DOWN;
	else if (cur > up_thd)
		return CLIMB_UP;
	else
		return CLIMB_NOT_RELIABLE;
}

int AF_PassMinMaxThd(cam_af_handle_t *handle)
{
	int max = handle->algo_params.max_avgFValue;
	int min = handle->algo_params.min_avgFValue;
	int thd = 0;

	if (handle->mode == AF_SINGLE) {
		switch (handle->algo_params.s_af_state) {
		case S_AF_INIT:
		case S_AF_JUDGE_DIR:
		case S_AF_IDLE:
			thd = 35;
			break;
		case S_AF_CLIMB_P1:
			thd = 60;
			break;
		case S_AF_CLIMB_P2:
		case S_AF_MOVE_PEAK:
			thd = 30;
			break;
		}
	} else if (handle->mode == AF_CONTINUOUS) {
		switch (handle->algo_params.c_af_state) {
		case C_AF_FIND_PEAK:
			thd = 50;
			break;
		case C_AF_INIT:
		case C_AF_TRACKING:
		case C_AF_CHECKPEAK:
		case C_AF_MONITORING:
		case C_AF_IDLE:
			thd = 10;
			break;
		}
	}
	ISP_VERBOSE("[%s] min %d, max %d, diff %d, thd %d\n", __FUNCTION__, min, max, abs(max - min),
		    max / thd);
	return max > 0 && (long long)abs(max - min) * 1000 / max > thd;
}

int AF_IsTargetFValueOK(cam_af_handle_t *handle)
{
	ISP_VERBOSE("[%s] max avgFvalue %d\n", __FUNCTION__, handle->algo_params.max_avgFValue);
	return handle->algo_params.max_avgFValue > FVALUE_OK;
}

void AF_ResetCnts(cam_af_handle_t *handle)
{
	if (handle->mode == AF_SINGLE) {
		handle->algo_params.MaxofWins = 0;
		handle->algo_params.PosofMaxofWins = 0;
		handle->algo_params.judge_max_fvalue = 0;
		handle->algo_params.judge_min_fvalue = FVALUE_MAX;
		handle->algo_params.judge_up_cnt = 0;
		handle->algo_params.judge_down_cnt = 0;
		handle->algo_params.judge_climb_cnt = 0;
		handle->algo_params.down_cnt = 0;
		handle->algo_params.up_cnt = 0;

		handle->algo_params.avgFValue = 0;
		handle->algo_params.avgPos = 0;
		handle->algo_params.max_avgFValue = 0;
		handle->algo_params.max_avgFValuePos = 0;
		handle->algo_params.min_avgFValue = FVALUE_MAX;
		handle->algo_params.max_avgPrevFValue = 0;
		handle->algo_params.max_avgPrevFValuePos = 0;
		handle->algo_params.min_avgFValuePos = 0;

		handle->algo_params.target_pos = 0;
		handle->algo_params.target_fvalue = 0;
		memset(handle->algo_params.Hist, 0, sizeof(handle->algo_params.Hist));
		AF_ClearMaxData(handle);
	} else {
		switch (handle->algo_params.c_af_state) {
		case C_AF_INIT:
		case C_AF_FIND_PEAK:
		case C_AF_IDLE:
			handle->algo_params.down_cnt = 0;
			handle->algo_params.up_cnt = 0;
			handle->algo_params.avgFValue = 0;
			handle->algo_params.avgPos = 0;
			handle->algo_params.max_avgFValue = 0;
			handle->algo_params.max_avgFValuePos = 0;
			handle->algo_params.min_avgFValue = FVALUE_MAX;
			handle->algo_params.max_avgPrevFValue = 0;
			handle->algo_params.max_avgPrevFValuePos = 0;
			handle->algo_params.min_avgFValuePos = 0;
			handle->algo_params.target_pos = 0;
			handle->algo_params.target_fvalue = 0;
			memset(handle->algo_params.Hist, 0, sizeof(handle->algo_params.Hist));
			AF_ClearMaxData(handle);
			/* fall through */
		case C_AF_CHECKPEAK:
		case C_AF_MONITORING:
			handle->algo_params.stable_cnt = 0;
			handle->algo_params.down_cnt = 0;
			handle->algo_params.switch_cnt = 0;
			memset(handle->algo_params.Hist, 0, sizeof(handle->algo_params.Hist));
			break;
		case C_AF_TRACKING:
			handle->algo_params.down_cnt = 0;
			handle->algo_params.switch_cnt = 0;
			break;
		}
	}
}

void AF_ClearMaxData(cam_af_handle_t *handle)
{
	int i;

	for (i = 0; i < handle->numWin; i++) {
		handle->algo_params.CurPos[i].Pos = 0;
		handle->algo_params.PrevPos[i].Pos = 0;
		handle->algo_params.Max[i].Pos = 0;
		handle->algo_params.CurPos[i].FValue = 0;
		handle->algo_params.PrevPos[i].FValue = 0;
		handle->algo_params.Max[i].FValue = 0;
	}
}

/* Small steps keep the motor quiet; the nearer the target, the smaller. */
int AF_QuitelyMoveToTarget(cam_af_handle_t *handle, int orig, int dest)
{
	int cur = orig;
	int thd1 = handle->motor_info.noise_limit;
	int thd2 = handle->motor_info.noise_limit >> 2;
	int thd3 = handle->motor_info.noise_limit >> 4;
	int step1 = handle->motor_info.step_spec.step15ms >> 2;
	int step2 = handle->motor_info.step_spec.step15ms >> 3;
	int step3 = handle->motor_info.step_spec.step15ms >> 4;

	if (cur > dest) {
		while (cur > dest) {
			if (cur > dest + thd1)
				cur -= step1;
			else if (cur > dest + thd2)
				cur -= step2;
			else if (cur > dest + dest + thd3)
				cur -= step3;
			else
				cur = dest;
			if (cur < dest)
				cur = dest;
			if (handle->motor)
				handle->motor->pAFMotor_SetGear(handle->motor, MOVE_QUICK);
			handle->pAF_SetPos(handle, cur, -1);
			handle->isp->pHal_WaitAF(handle->isp, 33);
			if (handle->mode == AF_CONTINUOUS) {
				handle->CurPos = cur;
				AF_FillFValue(handle);
				AF_RecordMax(handle);
			}
		}
	} else {
		handle->pAF_SetPos(handle, dest, 1);
		handle->isp->pHal_WaitAF(handle->isp, 33);
	}
	return dest;
}

/* Three samples around the largest focus value: a parabola goes through them. */
int AF_GetCoeff(cam_af_handle_t *handle, double (*coeff)[4], int *xout)
{
	double x[5] = {0};
	double y[5] = {0};
	int left_done = 0;
	int right_done = 0;
	int max_pos = handle->algo_params.max_avgFValuePos;
	int max_fvalue = handle->algo_params.max_avgFValue;
	int limit;
	int i;
	int j;

	x[1] = max_pos;
	y[1] = max_fvalue;
	limit = abs(HIST_NUM - max_pos);
	limit = limit < max_pos ? limit : max_pos;

	for (j = 0; j < HIST_NUM; j++) {
		if (max_pos - j >= 0 && max_pos - j < HIST_NUM &&
		    handle->algo_params.Hist[max_pos - j] != 0) {
			if (handle->algo_params.Hist[max_pos - j] < y[1 - left_done]) {
				if (left_done < 1 && j > SAMPLE_DISTANCE) {
					left_done++;
					x[0] = max_pos - j;
					y[0] = handle->algo_params.Hist[max_pos - j];
				}
			}
		}
		if (max_pos + j < HIST_NUM && handle->algo_params.Hist[max_pos + j] != 0) {
			if (handle->algo_params.Hist[max_pos + j] < y[1 + right_done]) {
				if (right_done < 1 && j > SAMPLE_DISTANCE) {
					right_done++;
					x[2] = max_pos + j;
					y[2] = handle->algo_params.Hist[max_pos + j];
				}
			}
		}
		if (left_done == 1 && right_done == 1)
			break;
	}

	if (left_done < 1 || right_done < 1) {
		ISP_ERR("[%s] limit/left/right %d, %d, %d\n", __FUNCTION__, limit, left_done,
			right_done);
		for (i = 0; i < 3; i++) {
			ISP_ERR("[%s] %d pos/value %g,%g\n", __FUNCTION__, i, x[i], y[i]);
			xout[i] = x[i];
		}
		return -1;
	}

	for (i = 0; i < 3; i++) {
		ISP_VERBOSE("[%s] %d pos/value %g,%g\n", __FUNCTION__, i, x[i], y[i]);
		xout[i] = x[i];
	}

	coeff[0][0] = x[0] * x[0];
	coeff[1][0] = x[1] * x[1];
	coeff[2][0] = x[2] * x[2];
	coeff[0][1] = x[0];
	coeff[1][1] = x[1];
	coeff[2][1] = x[2];
	coeff[0][2] = 1;
	coeff[1][2] = 1;
	coeff[2][2] = 1;
	coeff[0][3] = y[0];
	coeff[1][3] = y[1];
	coeff[2][3] = y[2];

	for (i = 0; i < 3; i++)
		ISP_VERBOSE("[%s] %016g %016g %016g %016g\n", __FUNCTION__, coeff[i][0], coeff[i][1],
			    coeff[i][2], coeff[i][3]);
	return 0;
}

int AF_FindPolyMax(cam_af_handle_t *handle)
{
	int x[5];
	double coeff[3][4];
	double a;
	double b;
	double c;
	double maxY;
	double maxX;
	double delta;
	double dA;
	double dB;
	double dC;
	int max_pos = handle->algo_params.max_avgFValuePos;

	memset(coeff, 0, sizeof(coeff));
	if (AF_GetCoeff(handle, coeff, x)) {
		ISP_ERR("[%s] cannot find enough samples\n", __FUNCTION__);
		return max_pos;
	}

	delta = coeff[0][0] * (coeff[1][1] * coeff[2][2] - coeff[1][2] * coeff[2][1]) -
		coeff[0][1] * (coeff[1][0] * coeff[2][2] - coeff[1][2] * coeff[2][0]) +
		coeff[0][2] * (coeff[1][0] * coeff[2][1] - coeff[1][1] * coeff[2][0]);
	dA = coeff[0][3] * (coeff[1][1] * coeff[2][2] - coeff[1][2] * coeff[2][1]) -
	     coeff[0][1] * (coeff[1][3] * coeff[2][2] - coeff[1][2] * coeff[2][3]) +
	     coeff[0][2] * (coeff[1][3] * coeff[2][1] - coeff[1][1] * coeff[2][3]);
	dB = coeff[0][0] * (coeff[1][3] * coeff[2][2] - coeff[1][2] * coeff[2][3]) -
	     coeff[0][3] * (coeff[1][0] * coeff[2][2] - coeff[1][2] * coeff[2][0]) +
	     coeff[0][2] * (coeff[1][0] * coeff[2][3] - coeff[1][3] * coeff[2][0]);
	dC = coeff[0][0] * (coeff[1][1] * coeff[2][3] - coeff[1][3] * coeff[2][1]) -
	     coeff[0][1] * (coeff[1][0] * coeff[2][3] - coeff[1][3] * coeff[2][0]) +
	     coeff[0][3] * (coeff[1][0] * coeff[2][1] - coeff[1][1] * coeff[2][0]);
	ISP_VERBOSE("[%s] delta/dA/dB/dC = %016g, %016g, %016g, %016g\n", __FUNCTION__, delta, dA,
		    dB, dC);

	if (delta != 0) {
		a = dA / delta;
		b = dB / delta;
		c = dC / delta;
		ISP_VERBOSE("[%s] a/b/c = %016g, %016g, %016g\n", __FUNCTION__, a, b, c);
		if (a > 0) {
			ISP_ERR("[%s] Curve open up\n", __FUNCTION__);
			return max_pos;
		} else if (a < 0) {
			maxY = -(b * b - 4 * a * c) / (4 * a);
			maxX = -b / (2 * a);
			if ((int)maxX > x[2] || (int)maxX < x[0]) {
				ISP_ERR("[%s] out of range Y:%g, X:%g, (%d, %d)\n", __FUNCTION__,
					maxY, maxX, x[2], x[0]);
				return max_pos;
			}
			ISP_VERBOSE("[%s] Return top %d\n", __FUNCTION__, (int)maxX);
			return maxX;
		} else {
			ISP_ERR("[%s] a = 0\n", __FUNCTION__);
			return max_pos;
		}
	} else {
		ISP_ERR("[%s] delta = 0\n", __FUNCTION__);
		return max_pos;
	}
}

static void _AF_KeepInRange(cam_af_handle_t *handle, int min, int max)
{
	/* CurPos has no sign, a step below 0 would look like a very large position. */
	int pos = handle->CurPos;

	if (pos > max)
		handle->CurPos = max;
	if (pos < min)
		handle->CurPos = min;
}

static int do_S_AF(cam_af_handle_t *handle)
{
	int nPosMinLimit = 0;
	int nPosMaxLimit = 0;
	CLIMB_STATUS status = CLIMB_NOT_RELIABLE;
	RANGE_STATUS range = OUT_RANGE;
	static int skip;

	skip++;
	if (handle->sm_state == AF_SM_INIT) {
		if (handle->algo_params.s_af_state == S_AF_IDLE)
			handle->algo_params.s_af_state = S_AF_INIT;
		else if (handle->algo_params.s_af_state == S_AF_INIT)
			return 0;
	} else if (handle->sm_state == AF_SM_RUN) {
		if (handle->algo_params.s_af_state == S_AF_INIT ||
		    handle->algo_params.s_af_state == S_AF_IDLE)
			handle->algo_params.s_af_state = S_AF_JUDGE_DIR;
	} else if (handle->sm_state == AF_SM_STOP) {
		handle->algo_params.s_af_state = S_AF_IDLE;
	}

	switch (handle->algo_params.s_af_state) {
	case S_AF_JUDGE_DIR:
	case S_AF_CLIMB_P1:
	case S_AF_CLIMB_P2:
	case S_AF_MOVE_PEAK:
		AF_FillFValue(handle);
		AF_RecordMax(handle);
		AF_GetMaxofWins(handle);
		AF_GetStep(handle);
		AF_GetSearchRange(handle, &nPosMinLimit, &nPosMaxLimit);
		status = AF_CheckClimbStatus(handle);
		range = AF_CheckRange(handle, handle->algo_params.dir, nPosMaxLimit, nPosMinLimit);
		break;
	case S_AF_INIT:
	case S_AF_IDLE:
		AF_FillFValue(handle);
		AF_GetStep(handle);
		AF_GetSearchRange(handle, &nPosMinLimit, &nPosMaxLimit);
		break;
	}

	if (handle->sm_state == AF_SM_RUN)
		ISP_VERBOSE("[%s] #########Pos/Fvalue/max pos/max fvalue (%d, %d, %d, %d, %d) ########### \n",
			    __FUNCTION__, handle->CurPos, handle->algo_params.cur_step,
			    handle->algo_params.avgFValue, handle->algo_params.max_avgFValuePos,
			    handle->algo_params.max_avgFValue);

	switch (handle->algo_params.s_af_state) {
	case S_AF_INIT:
		handle->status = AF_STS_IDLE;
		handle->algo_params.down_thd = 3;
		handle->algo_params.down_cnt = 0;

		handle->algo_params.up_fvalue_thd = 1;
		handle->algo_params.down_fvalue_thd = -1;

		handle->algo_params.MaxofWins = 0;
		handle->algo_params.PosofMaxofWins = 0;
		handle->algo_params.max_avgFValue = 0;
		handle->algo_params.min_avgFValue = 0xffff;

		handle->algo_params.avgPos = nPosMinLimit + 1;

		handle->algo_params.judge_max_fvalue = 0;
		handle->algo_params.judge_min_fvalue = FVALUE_MAX;
		handle->algo_params.judge_climb_thd = 3;
		handle->algo_params.judge_climb_cnt = 0;
		handle->algo_params.judge_cnt_limit = 5;
		handle->algo_params.judge_up_cnt = 0;
		handle->algo_params.judge_down_cnt = 0;
		handle->algo_params.dir = -1;
		handle->CurPos = nPosMinLimit + 1;
		AF_ResetCnts(handle);
		break;
	case S_AF_JUDGE_DIR:
		handle->status = AF_STS_BUSY;
		ISP_VERBOSE("[%s] JUDGE_DIR: Pos/up/down (%d, %d, %d) max/min ((%d,%d),(%d,%d))\n",
			    __FUNCTION__, handle->CurPos, handle->algo_params.judge_up_cnt,
			    handle->algo_params.judge_down_cnt, handle->algo_params.judge_max_pos,
			    handle->algo_params.judge_max_fvalue, handle->algo_params.judge_min_pos,
			    handle->algo_params.judge_min_fvalue);
		if (status == CLIMB_UP) {
			handle->algo_params.judge_up_cnt++;
			handle->algo_params.judge_down_cnt = 0;
		} else if (status == CLIMB_DOWN) {
			handle->algo_params.judge_down_cnt++;
			handle->algo_params.judge_up_cnt = 0;
		}

		handle->algo_params.judge_climb_cnt++;
		if (handle->algo_params.judge_down_cnt >= handle->algo_params.judge_climb_thd ||
		    handle->algo_params.judge_up_cnt >= handle->algo_params.judge_climb_thd) {
			if (handle->algo_params.judge_down_cnt >=
			    handle->algo_params.judge_climb_thd)
				AF_SwitchDir(&handle->algo_params.dir);
			handle->algo_params.s_af_state = S_AF_CLIMB_P1;
		} else if (handle->algo_params.judge_climb_cnt >=
			   handle->algo_params.judge_cnt_limit) {
			if (AF_PassMinMaxThd(handle)) {
				if (handle->algo_params.judge_max_pos >
				    handle->algo_params.judge_min_pos)
					handle->algo_params.dir = 1;
				else
					handle->algo_params.dir = -1;
			} else {
				handle->CurPos = AF_QuitelyMoveToTarget(handle, handle->CurPos,
									nPosMinLimit + 1);
				handle->algo_params.dir = 1;
			}
			handle->algo_params.s_af_state = S_AF_CLIMB_P1;
		} else if (range == OUT_RANGE) {
			AF_SwitchDir(&handle->algo_params.dir);
			handle->algo_params.s_af_state = S_AF_CLIMB_P1;
			break;
		}
		handle->CurPos += handle->algo_params.cur_step * handle->algo_params.dir;
		break;
	case S_AF_CLIMB_P1:
		if (range == OUT_RANGE) {
			handle->algo_params.down_cnt = 0;
			handle->algo_params.s_af_state = S_AF_MOVE_PEAK;
			AF_PrepareToPeak(handle);
			break;
		}
		if (status == CLIMB_DOWN) {
			if (AF_PassMinMaxThd(handle))
				handle->algo_params.down_cnt++;
			if (handle->algo_params.down_cnt >= handle->algo_params.down_thd) {
				handle->algo_params.down_cnt = 0;
				handle->algo_params.s_af_state = S_AF_MOVE_PEAK;
				AF_PrepareToPeak(handle);
				break;
			}
		} else {
			handle->algo_params.down_cnt = 0;
		}
		handle->CurPos += handle->algo_params.cur_step * handle->algo_params.dir;
		break;
	case S_AF_CLIMB_P2:
		if (handle->CurPos == handle->algo_params.target_pos) {
			handle->algo_params.s_af_state = S_AF_MOVE_PEAK;
			AF_PrepareToPeak(handle);
			break;
		}
		if (range == OUT_RANGE) {
			handle->algo_params.s_af_state = S_AF_MOVE_PEAK;
			AF_PrepareToPeak(handle);
			break;
		}
		if (status == CLIMB_UP) {
			handle->algo_params.down_cnt = 0;
		} else if (status == CLIMB_DOWN) {
			if (AF_PassMinMaxThd(handle))
				handle->algo_params.down_cnt++;
			if (handle->algo_params.down_cnt >= handle->algo_params.down_thd) {
				handle->algo_params.down_cnt = 0;
				handle->algo_params.s_af_state = S_AF_MOVE_PEAK;
				AF_PrepareToPeak(handle);
				break;
			}
		}
		handle->CurPos += handle->algo_params.cur_step * handle->algo_params.dir;
		break;
	case S_AF_MOVE_PEAK:
		if (status != CLIMB_DOWN && range == IN_RANGE) {
			handle->algo_params.down_cnt = 0;
			handle->CurPos += handle->algo_params.cur_step * handle->algo_params.dir;
			break;
		}
		if ((handle->algo_params.dir > 0 &&
		     handle->CurPos > handle->algo_params.target_pos) ||
		    (handle->algo_params.dir < 0 &&
		     handle->CurPos < handle->algo_params.target_pos))
			handle->algo_params.down_cnt++;
		if (handle->algo_params.down_cnt > 0 || range == OUT_RANGE) {
			if (AF_IsTargetFValueOK(handle)) {
				handle->CurPos = AF_QuitelyMoveToTarget(handle, handle->CurPos,
									AF_FindPolyMax(handle));
				ISP_VERBOSE("[%s] Success!\n", __FUNCTION__);
				handle->user_op = AF_SM_STOP;
				handle->algo_params.s_af_state = S_AF_IDLE;
				handle->status = AF_STS_SUCCESS;
			} else {
				handle->CurPos = AF_QuitelyMoveToTarget(handle, handle->CurPos,
									handle->CurSearchRange.min + 1);
				ISP_VERBOSE("[%s] Fail!\n", __FUNCTION__);
				handle->user_op = AF_SM_STOP;
				handle->algo_params.s_af_state = S_AF_IDLE;
				handle->status = AF_STS_FAIL;
			}
			AF_ResetCnts(handle);
			AF_SwitchDir(&handle->algo_params.dir);
			ISP_VERBOSE("[%s] Final Pos %d\n", __FUNCTION__, handle->CurPos);
		} else {
			handle->CurPos += handle->algo_params.cur_step * handle->algo_params.dir;
		}
		break;
	case S_AF_IDLE:
		break;
	}

	_AF_KeepInRange(handle, nPosMinLimit, nPosMaxLimit);

	if (handle->algo_params.s_af_state != S_AF_IDLE && handle->motor) {
		handle->motor->pAFMotor_SetGear(handle->motor, MOVE_QUICK);
		handle->pAF_SetPos(handle, handle->CurPos, handle->algo_params.dir);
	}
	return 0;
}

static int do_C_AF(cam_af_handle_t *handle)
{
	int nPosMinLimit = 0;
	int nPosMaxLimit = 0;
	CLIMB_STATUS status = CLIMB_UP;
	RANGE_STATUS range = OUT_RANGE;
	int thd1;
	int thd2;
	int diff;
	static int skip;

	skip++;
	if (handle->sm_state == AF_SM_RUN) {
		if (handle->algo_params.c_af_state == C_AF_IDLE)
			handle->algo_params.c_af_state = C_AF_INIT;
	} else if (handle->sm_state == AF_SM_STOP) {
		handle->algo_params.c_af_state = C_AF_IDLE;
	}

	switch (handle->algo_params.c_af_state) {
	case C_AF_FIND_PEAK:
	case C_AF_TRACKING:
	case C_AF_CHECKPEAK:
	case C_AF_MONITORING:
		AF_FillFValue(handle);
		AF_RecordMax(handle);
		AF_GetMaxofWins(handle);
		AF_GetStep(handle);
		AF_GetSearchRange(handle, &nPosMinLimit, &nPosMaxLimit);
		status = AF_CheckClimbStatus(handle);
		range = AF_CheckRange(handle, handle->algo_params.dir, nPosMaxLimit, nPosMinLimit);
		break;
	case C_AF_INIT:
	case C_AF_IDLE:
		AF_FillFValue(handle);
		AF_GetStep(handle);
		AF_GetSearchRange(handle, &nPosMinLimit, &nPosMaxLimit);
		break;
	}

	if (handle->algo_params.c_af_state != C_AF_IDLE &&
	    handle->algo_params.c_af_state != C_AF_INIT &&
	    handle->algo_params.c_af_state != C_AF_MONITORING)
		ISP_VERBOSE("[%s] #########dir/Pos/Fvalue/max pos/max fvalue (%d, %d, %d, %d, %d) ########### \n",
			    __FUNCTION__, handle->algo_params.dir, handle->CurPos,
			    handle->algo_params.avgFValue, handle->algo_params.max_avgFValuePos,
			    handle->algo_params.max_avgFValue);

	switch (handle->algo_params.c_af_state) {
	case C_AF_INIT:
		handle->status = AF_STS_IDLE;
		handle->algo_params.down_thd = 2;
		handle->algo_params.down_cnt = 0;
		handle->algo_params.switch_cnt = 0;

		handle->algo_params.up_fvalue_thd = 1;
		handle->algo_params.down_fvalue_thd = -1;
		handle->algo_params.dir = 1;
		handle->CurPos = AF_QuitelyMoveToTarget(handle, handle->CurPos, nPosMinLimit + 1);
		AF_ResetCnts(handle);
		handle->algo_params.c_af_state = C_AF_FIND_PEAK;
		AF_FillFValue(handle);
		AF_RecordMax(handle);
		AF_GetStep(handle);
		handle->CurPos += handle->algo_params.cur_step * handle->algo_params.dir;
		break;
	case C_AF_FIND_PEAK:
		handle->status = AF_STS_BUSY;
		if (range == OUT_RANGE) {
			handle->algo_params.down_cnt = 0;
			handle->algo_params.c_af_state = C_AF_TRACKING;
			AF_PrepareToPeak(handle);
			break;
		}
		if (status == CLIMB_DOWN) {
			if (AF_PassMinMaxThd(handle))
				handle->algo_params.down_cnt++;
			if (handle->algo_params.down_cnt >= handle->algo_params.down_thd) {
				handle->algo_params.down_cnt = 0;
				handle->algo_params.c_af_state = C_AF_TRACKING;
				AF_PrepareToPeak(handle);
				break;
			}
		} else {
			handle->algo_params.down_cnt = 0;
		}
		handle->CurPos += handle->algo_params.cur_step * handle->algo_params.dir;
		break;
	case C_AF_TRACKING:
		if (range == OUT_RANGE) {
			ISP_VERBOSE("[%s] C_AF_TRACKING OUT_RANGE (%d, %d) cnt %d\n", __FUNCTION__,
				    nPosMinLimit, nPosMaxLimit, handle->algo_params.switch_cnt);
			AF_SwitchDir(&handle->algo_params.dir);
			handle->algo_params.switch_cnt++;
			if (handle->algo_params.switch_cnt > 1) {
				handle->algo_params.c_af_state = C_AF_CHECKPEAK;
				handle->CurPos = AF_QuitelyMoveToTarget(handle, handle->CurPos,
									AF_FindPolyMax(handle));
				break;
			}
			handle->algo_params.max_avgFValue = 0;
			handle->algo_params.max_avgFValuePos = 0;
			memset(handle->algo_params.Hist, 0, sizeof(handle->algo_params.Hist));
		} else if (status == CLIMB_DOWN) {
			if (AF_PassMinMaxThd(handle))
				handle->algo_params.down_cnt++;
			if (handle->algo_params.down_cnt >= handle->algo_params.down_thd &&
			    (handle->algo_params.up_cnt || handle->algo_params.switch_cnt > 1)) {
				if (handle->algo_params.up_cnt)
					handle->algo_params.down_cnt = 0;
				handle->algo_params.c_af_state = C_AF_CHECKPEAK;
				handle->CurPos = AF_QuitelyMoveToTarget(handle, handle->CurPos,
									AF_FindPolyMax(handle));
				break;
			}
		} else if (status == CLIMB_UP) {
			handle->algo_params.down_cnt = 0;
			handle->algo_params.up_cnt++;
		} else {
			handle->algo_params.down_cnt = 0;
		}
		handle->CurPos += handle->algo_params.cur_step * handle->algo_params.dir;
		break;
	case C_AF_CHECKPEAK:
		ISP_VERBOSE("[%s] C_AF_CHECKPEAK pos/fvale %d,%d\n", __FUNCTION__, handle->CurPos,
			    handle->algo_params.max_avgFValue);
		handle->algo_params.c_af_state = C_AF_MONITORING;
		handle->algo_params.stable_thd = 3;
		handle->algo_params.stable_cnt = 0;
		break;
	case C_AF_MONITORING:
		handle->status = AF_STS_SUCCESS;
		diff = abs((int)(handle->algo_params.avgFValue - handle->algo_params.max_avgFValue));
		thd1 = (u64)handle->algo_params.max_avgFValue * 200 / 1000;
		thd2 = (u64)handle->algo_params.max_avgFValue * 120 / 1000;
		if (diff > thd2)
			handle->algo_params.stable_cnt++;

		if (diff > thd1 || !handle->ae->pAE_isStable(handle->ae)) {
			ISP_VERBOSE("[%s] C_AF_MONITORING->C_AF_INIT\n", __FUNCTION__);
			ISP_VERBOSE("[%s] diff %d, thd1 %d, thd2 %d, cnt %d\n", __FUNCTION__, diff,
				    thd1, thd2, handle->algo_params.stable_cnt);
			handle->algo_params.c_af_state = C_AF_INIT;
		} else if (diff > thd2) {
			ISP_VERBOSE("[%s] C_AF_MONITORING->C_AF_TRACKING\n", __FUNCTION__);
			ISP_VERBOSE("[%s] diff %d, thd1 %d, thd2 %d, cnt %d\n", __FUNCTION__, diff,
				    thd1, thd2, handle->algo_params.stable_cnt);
			handle->algo_params.max_avgPrevFValue = handle->algo_params.max_avgFValue;
			handle->algo_params.max_avgPrevFValuePos =
				handle->algo_params.max_avgFValuePos;
			handle->algo_params.down_thd = 2;
			handle->algo_params.peak_pos = handle->algo_params.max_avgFValuePos;
			AF_ResetCnts(handle);
			handle->algo_params.c_af_state = C_AF_TRACKING;
		} else {
			handle->algo_params.stable_cnt = 0;
		}
		break;
	case C_AF_IDLE:
		AF_ResetCnts(handle);
		break;
	}

	_AF_KeepInRange(handle, nPosMinLimit, nPosMaxLimit);

	if (handle->algo_params.c_af_state != C_AF_IDLE && handle->motor) {
		handle->motor->pAFMotor_SetGear(handle->motor, MOVE_QUICK);
		handle->pAF_SetPos(handle, handle->CurPos, handle->algo_params.dir);
	}
	return 0;
}

static int pAF_SetPos(cam_af_handle_t *handle, int pos, int idx)
{
	if (handle->sensor && handle->sensor->isp_type == CAMSENSOR_ISP_SOC) {
		if (handle->sensor->sen_ctl.senTbl_SetAFPos)
			return handle->sensor->sen_ctl.senTbl_SetAFPos(handle->sensor, pos);
		ISP_ERR("[%s] Not implemented\n", __FUNCTION__);
		return -1;
	}
	if (handle->motor && handle->motor->pAFMotor_SetPos)
		return handle->motor->pAFMotor_SetPos(handle->motor, pos, idx);
	return -1;
}

static void _AF_ThreadCleanup(void *arg)
{
}

/* The focus thread: runs until it is cancelled. */
static int pAF_StateMachine(cam_af_handle_t *handle)
{
	handle->sm_state = AF_SM_INIT;

	pthread_cleanup_push(_AF_ThreadCleanup, NULL);
	while (1) {
		if (handle->isp->pHal_WaitAF(handle->isp, 3000))
			continue;

		handle->sm_state = handle->user_op;
		switch (handle->mode) {
		case AF_SINGLE:
			do_S_AF(handle);
			break;
		case AF_CONTINUOUS:
			do_C_AF(handle);
			break;
		default:
			break;
		}
	}
	pthread_cleanup_pop(0);
	return 0;
}

/* Commands typed at the console, for example "range 1". */
static void pAF_TESTPIN(cam_af_handle_t *handle)
{
	int i;
	int opt = 0;
	AF_STS status;
	static char buffer[512];
	static char *subopts;
	const char *token[] = {
		"mode", "range", "enable", "disable", "start", "stop",
		"pos", "status", "testint", "exit", NULL,
	};

	while (1) {
		memset(buffer, 0, sizeof(buffer));
		subopts = buffer;
		for (i = 0; i < 10; i++)
			ISP_VERBOSE("token[%d]:%s\n", i, token[i]);
		fgets(buffer, 128, stdin);
		for (i = 0; i < 10; i++) {
			while (*subopts == '\t' || *subopts == ' ')
				subopts++;
			if (!strncmp(token[i], subopts, strlen(token[i]))) {
				subopts += strlen(token[i]);
				while ((*subopts == ' ' || *subopts == '\t') && *subopts != 0)
					subopts++;
				opt = i;
				break;
			}
		}

		switch (opt) {
		case 0:
			handle->pAF_SetMode(handle, strtol(subopts, NULL, 10));
			break;
		case 1:
			handle->pAF_SetSearchRange(handle, strtol(subopts, NULL, 10));
			/* fall through */
		case 2:
			handle->pAF_Enable(handle);
			break;
		case 3:
			handle->pAF_Disable(handle);
			break;
		case 4:
			handle->pAF_Start(handle);
			break;
		case 5:
			handle->pAF_Stop(handle);
			break;
		case 6:
			handle->pAF_SetPos(handle, strtol(subopts, NULL, 10), 0);
			break;
		case 7:
			handle->pAF_GetStatus(handle, &status);
			break;
		case 9:
			return;
		}
	}
}

static int pAF_InitHandle(cam_af_handle_t *handle)
{
	int nI;

	handle->pAF_SetScene = pAF_SetScene;
	handle->pAF_GetWin = pAF_GetWin;
	handle->pAF_SetWin = pAF_SetWin;
	handle->pAF_Enable = pAF_Enable;
	handle->pAF_Disable = pAF_Disable;
	handle->pAF_StateMachine = pAF_StateMachine;
	handle->pAF_Start = pAF_Start;
	handle->pAF_Stop = pAF_Stop;
	handle->pAF_SetMode = pAF_SetMode;
	handle->pAF_SetPos = pAF_SetPos;
	handle->pAF_GetStatus = pAF_GetStatus;
	handle->pAF_GetState = pAF_GetState;
	handle->pAF_ChangeAE = pAF_ChangeAE;
	handle->pAF_ChangeMotor = pAF_ChangeMotor;
	handle->pAF_SetSearchRange = pAF_SetSearchRange;
	handle->pAF_TESTPIN = pAF_TESTPIN;
	handle->pAF_GetFocalLength = pAF_GetFocalLength;
	handle->pAF_SetWinCfg = pAF_SetWinCfg;
	handle->pAF_GetWinNum = pAF_GetWinNum;
	handle->pAF_Parking = pAF_Parking;
	handle->pAF_GetFValue = pAF_GetFValue;

	handle->afwin_cfg.nPERCENT_W_AUTO = 102;
	handle->afwin_cfg.nPERCENT_H_AUTO = 102;
	handle->afwin_cfg.nPERCENT_W_LAND = 102;
	handle->afwin_cfg.nPERCENT_H_LAND = 128;
	handle->afwin_cfg.nPERCENT_W_PORT = 64;
	handle->afwin_cfg.nPERCENT_H_PORT = 102;
	handle->afwin_cfg.nPERCENT_W_SUNSET = 64;
	handle->afwin_cfg.nPERCENT_H_SUNSET = 102;
	handle->afwin_cfg.nPERCENT_W_NIGHT = 64;
	handle->afwin_cfg.nPERCENT_H_NIGHT = 102;
	handle->afwin_cfg.afwin_mode = AF_WIN_SINGLE;

	handle->isp->pHal_AF_GetNumWins(handle->isp, (volatile int *)&handle->numWin);
	handle->algo_params.Max = IspSysCalloc(1, handle->numWin * sizeof(AF_FValuePos));
	handle->algo_params.CurPos = IspSysCalloc(1, handle->numWin * sizeof(AF_FValuePos));
	handle->algo_params.PrevPos = IspSysCalloc(1, handle->numWin * sizeof(AF_FValuePos));
	handle->afwin_cfg.nWeight[0] = 1;
	for (nI = 1; nI < 5; nI++)
		handle->afwin_cfg.nWeight[nI] = 1;

	if (handle->motor && handle->motor->pAFMotor_GetInfo)
		handle->motor->pAFMotor_GetInfo(handle->motor, &handle->motor_info);

	handle->mode = AF_SINGLE;
	handle->scene = AF_SCENE_NORMAL;
	handle->pAF_SetSearchRange(handle, AF_RANGE_NORMAL);
	handle->pAF_SetScene(handle, AF_SCENE_NORMAL);
	handle->sm_state = handle->user_op = AF_SM_INIT;
	handle->status = AF_STS_IDLE;

	handle->algo_params.s_af_state = S_AF_IDLE;
	handle->algo_params.c_af_state = C_AF_INIT;

	handle->algo_params.down_thd = 3;
	handle->algo_params.down_cnt = 0;

	handle->algo_params.up_fvalue_thd = 1;
	handle->algo_params.down_fvalue_thd = -1;

	handle->algo_params.MaxofWins = 0;
	handle->algo_params.PosofMaxofWins = 0;
	handle->algo_params.max_avgFValue = 0;
	handle->algo_params.min_avgFValue = 0xffff;

	handle->algo_params.avgPos = 0;
	for (nI = 0; nI < handle->numWin; nI++) {
		handle->algo_params.CurPos[nI].Pos = 0;
		handle->algo_params.PrevPos[nI].Pos = 0;
		handle->algo_params.Max[nI].Pos = 0;
		handle->algo_params.CurPos[nI].FValue = 0;
		handle->algo_params.PrevPos[nI].FValue = 0;
		handle->algo_params.Max[nI].FValue = 0;
		handle->FValues[nI] = 0;
	}
	handle->algo_params.judge_max_fvalue = 0;
	handle->algo_params.judge_min_fvalue = FVALUE_MAX;
	handle->algo_params.judge_climb_thd = 3;
	handle->algo_params.judge_climb_cnt = 0;
	handle->algo_params.judge_cnt_limit = 4;
	handle->algo_params.judge_up_cnt = 0;
	handle->algo_params.judge_down_cnt = 0;
	handle->algo_params.dir = 1;
	return 0;
}

int af_handle_init(void *handle, isp_hal_handle_t *isp, cam_ae_handle_t *ae,
		   cam_af_motor_handle_t *motor, camsensor_handle_t *sensor)
{
	ISP_VERBOSE("Build Info:Nov 29 2017|15:58:40|src/drv_cam_autofocus.c");
	pthread_mutex_lock(&gOpenCloseBarrier);

	if (singleton) {
		*(cam_af_handle_t **)handle = singleton;
		pthread_mutex_unlock(&gOpenCloseBarrier);
		return 0;
	}
	singleton = IspSysCalloc(1, sizeof(cam_af_handle_t));
	if (!singleton) {
		pthread_mutex_unlock(&gOpenCloseBarrier);
		return -1;
	}

	pthread_mutex_init(&singleton->CmdMutex, NULL);
	pthread_cond_init(&singleton->CmdCond, NULL);

	singleton->isp = isp;
	singleton->ae = ae;
	singleton->motor = motor;
	singleton->sensor = sensor;
	pAF_InitHandle(singleton);

	*(cam_af_handle_t **)handle = singleton;
	pthread_mutex_unlock(&gOpenCloseBarrier);
	return 0;
}

int af_handle_release(void *phandle)
{
	return 0;
}
