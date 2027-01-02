#include <arm_neon.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <android/log.h>
#include "algo_mgr.h"
#include "camlog.h"
#include "cutils/properties.h"
#include "cus_3a_mid_layer.h"
#include "drv_ms_camera_sensor.h"
#include "drv_ms_rwcfg.h"
#include "infinity3e_reg_isp8.h"
#include "iq_regset.h"
#include "drv_cam_autoexposure.h"

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define CLAMP(v, lo, hi) ((v) > (hi) ? (hi) : ((v) < (lo) ? (lo) : (v)))
#define ABS(v) ((v) < 0 ? -(v) : (v))

/* Bits of cam_ae_handle_t.uDbgLevel. */
#define DBG_EXPO 0x1
#define DBG_SENSOR 0x2
#define DBG_HIST 0x4
#define DBG_PROFILING 0x8
#define DBG_API 0x20
#define DBG_LIMIT 0x80

#define AE_LOG(...) __android_log_print(ANDROID_LOG_VERBOSE, "AE", __VA_ARGS__)
#define AE_DBG(bit, ...) do { \
	if (handle->uDbgLevel & (bit)) \
		AE_LOG(__VA_ARGS__); \
} while (0)
#define AE_API(fmt, ...) AE_DBG(DBG_API, "[%s] " fmt, __FUNCTION__, ##__VA_ARGS__)
#define AE_ERR_(...) __android_log_print(ANDROID_LOG_ERROR, "AE", __VA_ARGS__)
#define AE_ERR(fmt, ...) __android_log_print(ANDROID_LOG_ERROR, "AE", "[%s] " fmt, __FUNCTION__, ##__VA_ARGS__)

/* The statistics grid, and the number of hardware lines it stands for. */
#define GRID_W 128
#define GRID_H 80
#define GRID_HW_H 90

#define GAIN_1X 1024
#define EXPO_POINT_NUM 16

/*
 * APEX values are kept in 1/16384 steps. Gains are 1024 based, 1x stands for
 * ISO 3.125 * 32.
 */
#define APEX_BASE 16384.0
#define FN2AV(fn) (log2((fn) / 10.0) * (2.0 * APEX_BASE) + 0.5)
#define US2TV(us) (log2((us) / 1000000.0) * -APEX_BASE + 0.5)
#define GAIN2SV(gain) (log2((gain) * 100.0 / 3200.0) * APEX_BASE)
#define ISO2SV(iso) (log2((iso) / 3.125) * APEX_BASE)
#define AV2FN(av) (pow(2, (av) / (2.0 * APEX_BASE)) * 10.0 + 0.5)
#define TV2US(tv) (pow(2, -(double)(tv) / APEX_BASE) * 1000000.0 + 0.5)
#define SV2ISO(sv) (pow(2, (sv) / APEX_BASE) * 3.125)
#define SV2GAIN(sv) (SV2ISO(sv) / 100.0 * 1024.0)

static s32 pAE_ConvExpoTbl(AE_APEX_EXPOTBL *pApexTbl, AE_EXPO_TBL *pCusTbl);
int pAE_CalHistogram(cam_ae_handle_t *handle, AE_HIST_SPEC *pHistSpec);
int pAE_GetWDRSceneTarget(cam_ae_handle_t *handle);

static cam_ae_handle_t *singleton;
static u32 ref_count;
static pthread_mutex_t gOpenCloseBarrier = PTHREAD_MUTEX_INITIALIZER;

static const s32 Log2LumxBASE[512] = {
	0, 0, 16384, 25968, 32768, 38042, 42352, 45996,
	49152, 51936, 54426, 56679, 58736, 60628, 62380, 64010,
	65536, 66969, 68320, 69598, 70810, 71964, 73063, 74114,
	75120, 76085, 77012, 77904, 78764, 79593, 80394, 81170,
	81920, 82647, 83353, 84038, 84704, 85352, 85982, 86596,
	87194, 87778, 88348, 88904, 89447, 89979, 90498, 91006,
	91504, 91991, 92469, 92937, 93396, 93846, 94288, 94722,
	95148, 95566, 95977, 96381, 96778, 97169, 97554, 97932,
	98304, 98670, 99031, 99387, 99737, 100082, 100422, 100757,
	101088, 101414, 101736, 102053, 102366, 102675, 102980, 103281,
	103578, 103872, 104162, 104449, 104732, 105011, 105288, 105561,
	105831, 106098, 106363, 106624, 106882, 107138, 107390, 107641,
	107888, 108133, 108375, 108615, 108853, 109088, 109321, 109552,
	109780, 110006, 110230, 110452, 110672, 110890, 111106, 111320,
	111532, 111742, 111950, 112157, 112361, 112564, 112765, 112965,
	113162, 113359, 113553, 113746, 113938, 114127, 114316, 114503,
	114688, 114872, 115054, 115236, 115415, 115594, 115771, 115947,
	116121, 116294, 116466, 116637, 116806, 116974, 117141, 117307,
	117472, 117636, 117798, 117959, 118120, 118279, 118437, 118594,
	118750, 118905, 119059, 119212, 119364, 119515, 119665, 119814,
	119962, 120110, 120256, 120402, 120546, 120690, 120833, 120975,
	121116, 121256, 121395, 121534, 121672, 121809, 121945, 122081,
	122215, 122349, 122482, 122615, 122747, 122877, 123008, 123137,
	123266, 123394, 123522, 123648, 123774, 123900, 124025, 124149,
	124272, 124395, 124517, 124638, 124759, 124880, 124999, 125118,
	125237, 125355, 125472, 125589, 125705, 125821, 125936, 126050,
	126164, 126277, 126390, 126502, 126614, 126725, 126836, 126946,
	127056, 127165, 127274, 127382, 127490, 127597, 127704, 127810,
	127916, 128021, 128126, 128230, 128334, 128438, 128541, 128643,
	128745, 128847, 128948, 129049, 129149, 129249, 129349, 129448,
	129546, 129645, 129743, 129840, 129937, 130034, 130130, 130226,
	130322, 130417, 130511, 130606, 130700, 130793, 130887, 130979,
	131072, 131164, 131256, 131347, 131438, 131529, 131620, 131710,
	131799, 131889, 131978, 132066, 132155, 132243, 132331, 132418,
	132505, 132592, 132678, 132764, 132850, 132936, 133021, 133106,
	133190, 133274, 133358, 133442, 133525, 133609, 133691, 133774,
	133856, 133938, 134020, 134101, 134182, 134263, 134343, 134424,
	134504, 134583, 134663, 134742, 134821, 134900, 134978, 135056,
	135134, 135212, 135289, 135366, 135443, 135520, 135596, 135672,
	135748, 135824, 135899, 135974, 136049, 136124, 136198, 136272,
	136346, 136420, 136494, 136567, 136640, 136713, 136786, 136858,
	136930, 137002, 137074, 137145, 137217, 137288, 137359, 137429,
	137500, 137570, 137640, 137710, 137779, 137849, 137918, 137987,
	138056, 138125, 138193, 138261, 138329, 138397, 138465, 138532,
	138599, 138666, 138733, 138800, 138866, 138933, 138999, 139065,
	139131, 139196, 139261, 139327, 139392, 139457, 139521, 139586,
	139650, 139714, 139778, 139842, 139906, 139969, 140032, 140095,
	140158, 140221, 140284, 140346, 140409, 140471, 140533, 140594,
	140656, 140718, 140779, 140840, 140901, 140962, 141022, 141083,
	141143, 141204, 141264, 141324, 141383, 141443, 141502, 141562,
	141621, 141680, 141739, 141798, 141856, 141915, 141973, 142031,
	142089, 142147, 142205, 142262, 142320, 142377, 142434, 142491,
	142548, 142605, 142661, 142718, 142774, 142830, 142886, 142942,
	142998, 143054, 143109, 143165, 143220, 143275, 143330, 143385,
	143440, 143495, 143549, 143604, 143658, 143712, 143766, 143820,
	143874, 143927, 143981, 144034, 144088, 144141, 144194, 144247,
	144300, 144352, 144405, 144457, 144510, 144562, 144614, 144666,
	144718, 144770, 144822, 144873, 144925, 144976, 145027, 145078,
	145129, 145180, 145231, 145281, 145332, 145383, 145433, 145483,
	145533, 145583, 145633, 145683, 145733, 145782, 145832, 145881,
	145930, 145980, 146029, 146078, 146127, 146175, 146224, 146273,
	146321, 146370, 146418, 146466, 146514, 146562, 146610, 146658,
	146706, 146753, 146801, 146848, 146895, 146943, 146990, 147037,
	147084, 147131, 147177, 147224, 147271, 147317, 147363, 147410,
};

static cam_ae_handle_t gAEHandles[1];

/* Logs the time since the last call with the same strTS. */
static inline void pAE_Profiling(PROF_t *strTS, char *pItemName)
{
	u8 uTSPrev = strTS->u4TSIdx;
	u8 uTSIdx = (strTS->u4TSIdx + 1) % 2;
	long long time_diff;

	strTS->u4TSIdx = uTSIdx;
	clock_gettime(CLOCK_REALTIME, &strTS->ts[uTSIdx]);
	time_diff = (long long)strTS->ts[uTSIdx].tv_sec * 1000000 + strTS->ts[uTSIdx].tv_nsec / 1000 -
		    ((long long)strTS->ts[uTSPrev].tv_sec * 1000000 + strTS->ts[uTSPrev].tv_nsec / 1000);
	AE_LOG("[%s] --%s-- USec:%lld\n", __FUNCTION__, pItemName, time_diff);
}

void pAE_ShowLUT(char *name, INTP_LUT lut)
{
}

static int pAE_Enable(cam_ae_handle_t *handle)
{
	pthread_mutex_lock(&handle->CmdMutex);
	handle->state = AE_SM_START;
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAE_Disable(cam_ae_handle_t *handle)
{
	pthread_mutex_lock(&handle->CmdMutex);
	handle->state = AE_SM_STOP;
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAE_Pause(cam_ae_handle_t *handle)
{
	pthread_mutex_lock(&handle->CmdMutex);
	handle->state = AE_SM_PAUSE;
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAE_Resume(cam_ae_handle_t *handle)
{
	pthread_mutex_lock(&handle->CmdMutex);
	if (handle->state == AE_SM_STOP)
		handle->state = AE_SM_START;
	else if (handle->state == AE_SM_PAUSE)
		handle->state = AE_SM_RESUME;
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAE_GetSMState(cam_ae_handle_t *handle)
{
	return handle->state;
}

static int pAE_SetScene(cam_ae_handle_t *handle, AE_SCENE scene)
{
	if (scene == AE_SCENE_AUTO)
		handle->user_setting.eSceneMode = SCENE_MODE_AUTO;
	else if (scene == AE_SCENE_NONE)
		handle->user_setting.eSceneMode = SCENE_MODE_OFF;
	else
		handle->user_setting.eSceneMode = SCENE_MODE_MANUAL;

	cfg_getcfgbyenum(DBG_AE_METERING_TYPE, &handle->strAEStat.eWinWght);
	switch (scene) {
	case AE_SCENE_NIGHT:
		handle->strAEStat.eWinWght = AE_CENTER_WGHT;
		break;
	case AE_SCENE_SPOTLIGHT:
		handle->strAEStat.eWinWght = AE_SPOT;
		break;
	default:
		break;
	}
	handle->user_setting.eWinWght = handle->strAEStat.eWinWght;
	handle->user_setting.eScene = scene;
	handle->user_setting_changed = TRUE;
	return 0;
}

static int pAE_GetScene(cam_ae_handle_t *handle, AE_SCENE *scene)
{
	*scene = handle->eScene;
	return 0;
}

static int pAE_SetNightVisionThd(cam_ae_handle_t *handle, s32 i4MinTurnOnBV, s32 i4MaxTurnOffBV)
{
	handle->user_setting.strIrLED.i4Max = i4MaxTurnOffBV;
	handle->user_setting.strIrLED.i4Min = i4MinTurnOnBV;
	handle->user_setting_changed = TRUE;
	return 0;
}

static bool pAE_needIRLED(cam_ae_handle_t *handle)
{
	s32 i4BVx10 = (handle->i4CurBV * 10 + 8192) / 16384;

	if (handle->bIrLedOn)
		return i4BVx10 < handle->strIrLED.i4Max;
	return i4BVx10 < handle->strIrLED.i4Min;
}

static int pAE_GetConvergeThd(cam_ae_handle_t *handle, u32 *Inthd, u32 *Outthd)
{
	*Inthd = handle->u2ConvIntoStableThd;
	*Outthd = handle->u2ConvOutStableThd;
	AE_API("In/Out: %d/%d\n", *Inthd, *Outthd);
	return 0;
}

static int pAE_SetConvergeThd(cam_ae_handle_t *handle, u32 Inthd, u32 Outthd)
{
	Inthd = CLAMP(Inthd, 1, 255);
	Outthd = CLAMP(Outthd, 1, 255);
	handle->user_setting.u2ConvIntoStableThd = Inthd;
	handle->user_setting.u2ConvOutStableThd = Outthd;
	handle->user_setting_changed = TRUE;
	AE_API("ae conv In/Out thd: %d,%d\n", Inthd, Outthd);
	return 0;
}

static int pAE_GetConvergeSpeed(cam_ae_handle_t *handle, u32 *speed_X, u32 *speed_Y)
{
	memcpy(speed_X, handle->user_setting.strConvRatio.i4X, sizeof(u32) * 4);
	memcpy(speed_Y, handle->user_setting.strConvRatio.i4Y, sizeof(u32) * 4);
	AE_API("\n");
	return 0;
}

static int pAE_SetConvergeSpeed(cam_ae_handle_t *handle, u32 *speed_X, u32 *speed_Y)
{
	INTP_LUT strConvRatio = {
		.i4X = { speed_X[0], speed_X[1], speed_X[2], speed_X[3] },
		.i4Y = { speed_Y[0], speed_Y[1], speed_Y[2], speed_Y[3] },
	};

	if (strConvRatio.i4Y[0] == 0 || strConvRatio.i4Y[3] == 0 ||
	    strConvRatio.i4X[3] == 0) {
		AE_ERR("Ratio should no be zero!!\n");
		return -1;
	}
	if (strConvRatio.i4Y[0] > 1024 || strConvRatio.i4Y[1] > 1024 ||
	    strConvRatio.i4Y[2] > 1024 || strConvRatio.i4Y[3] > 1024) {
		AE_ERR("Ratio should <= 1024!!\n");
		return -1;
	}
	strConvRatio.u2NumOfPoints = 4;
	handle->user_setting.strConvRatio = strConvRatio;
	handle->user_setting_changed = TRUE;
	AE_API("X:%d/%d/%d/%d, Y:%d/%d/%d/%d\n", speed_X[0], speed_X[1], speed_X[2],
	       speed_X[3], speed_Y[0], speed_Y[1], speed_Y[2], speed_Y[3]);
	return 0;
}

static int pAE_SetAEStrategyProp(cam_ae_handle_t *handle, u32 u4Strength, u32 u4Sensitivity)
{
	if (handle->strStrategyParam.eStrategy == AE_STGY_AUTO) {
		handle->strToneBalance.u4Strength = u4Strength;
		handle->strToneBalance.u4Sensitivity = u4Sensitivity;
	} else if (handle->strStrategyParam.eStrategy == AE_STGY_BRIGHTTONE) {
		handle->strStrategyBTDT.u4BTStrength = u4Strength;
		handle->strStrategyBTDT.u4BTSensitivity = u4Sensitivity;
	} else if (handle->strStrategyParam.eStrategy == AE_STGY_DARKTONE) {
		handle->strStrategyBTDT.u4DTStrength = u4Strength;
		handle->strStrategyBTDT.u4DTSensitivity = u4Sensitivity;
	}
	AE_API("u4Strength:%d, u4Sensitivity:%d\n", u4Strength, u4Sensitivity);
	return 0;
}

static int pAE_GetAEStrategyProp(cam_ae_handle_t *handle, u32 *u4Strength, u32 *u4Sensitivity)
{
	if (handle->strStrategyParam.eStrategy == AE_STGY_AUTO) {
		*u4Strength = handle->strToneBalance.u4Strength;
		*u4Sensitivity = handle->strToneBalance.u4Sensitivity;
	} else if (handle->strStrategyParam.eStrategy == AE_STGY_BRIGHTTONE) {
		*u4Strength = handle->strStrategyBTDT.u4BTStrength;
		*u4Sensitivity = handle->strStrategyBTDT.u4BTSensitivity;
	} else if (handle->strStrategyParam.eStrategy == AE_STGY_DARKTONE) {
		*u4Strength = handle->strStrategyBTDT.u4DTStrength;
		*u4Sensitivity = handle->strStrategyBTDT.u4DTSensitivity;
	}
	AE_API("u4Strength:%d, u4Sensitivity:%d\n", *u4Strength, *u4Sensitivity);
	return 0;
}

static int pAE_SetAEStrategy(cam_ae_handle_t *handle, AE_STRATEGY_PARAM strParam)
{
	AE_API("%d/%d/%d/%d upper[0]:%d/%d, lower[0]:%d/%d\n",
	       strParam.eStrategy, strParam.u4Weighting,
	       strParam.strLowerBound.u2NumOfPoints, strParam.strUpperBound.u2NumOfPoints,
	       strParam.strUpperBound.i4X[0], strParam.strUpperBound.i4Y[0],
	       strParam.strLowerBound.i4X[0], strParam.strLowerBound.i4Y[0]);
	if (strParam.strLowerBound.u2NumOfPoints == 0 || strParam.strUpperBound.u2NumOfPoints == 0) {
		AE_ERR("At least one value for Upper/Lower bound\n");
		return -1;
	}
	handle->user_setting.strStrategyParam = strParam;
	handle->user_setting_changed = TRUE;
	return 0;
}

static int pAE_GetAEStrategy(cam_ae_handle_t *handle, AE_STRATEGY_PARAM *strParam)
{
	*strParam = handle->user_setting.strStrategyParam;
	AE_API("Stgy:%d, Weight:%d, Up Y:%d,%d,%d,%d, Down Y:%d,%d,%d,%d\n",
	       handle->user_setting.strStrategyParam.eStrategy,
	       handle->user_setting.strStrategyParam.u4Weighting,
	       handle->user_setting.strStrategyParam.strUpperBound.i4Y[0],
	       handle->user_setting.strStrategyParam.strUpperBound.i4Y[1],
	       handle->user_setting.strStrategyParam.strUpperBound.i4Y[2],
	       handle->user_setting.strStrategyParam.strUpperBound.i4Y[3],
	       handle->user_setting.strStrategyParam.strLowerBound.i4Y[0],
	       handle->user_setting.strStrategyParam.strLowerBound.i4Y[1],
	       handle->user_setting.strStrategyParam.strLowerBound.i4Y[2],
	       handle->user_setting.strStrategyParam.strLowerBound.i4Y[3]);
	return 0;
}

static int pAE_SetFastMode(cam_ae_handle_t *handle, bool enable)
{
	AE_API("\n");
	handle->bOneShot = enable;
	return 0;
}

static int pAE_SetNthWin(cam_ae_handle_t *handle, int idx, AE_WIN win)
{
	s32 i4Width, i4Height;
	s32 i4Left, i4Right;
	s32 i4Upper, i4Down;
	u32 u4StepX, u4StepY;
	int u4W, u4H;
	int i;

	win.u4RatioX = CLAMP(win.u4RatioX, 4, 1024);
	win.u4RatioY = CLAMP(win.u4RatioY, 4, 1024);
	/* 32 edges are stored, one more than there are blocks. */
	win.u4NumX = CLAMP(win.u4NumX, 1, 31);
	win.u4NumY = CLAMP(win.u4NumY, 1, 31);

	i4Width = (win.u4RatioX * GRID_W + 512) >> 10;
	i4Height = (win.u4RatioY * GRID_H + 512) >> 10;

	i4Left = CLAMP(win.i4CenterOffsetX + ((GRID_W - i4Width) >> 1), 0, GRID_W);
	i4Right = CLAMP(i4Left + i4Width, 0, GRID_W);
	i4Upper = CLAMP(win.i4CenterOffsetY * GRID_H / GRID_HW_H + ((GRID_H - i4Height) >> 1), 0, GRID_H);
	i4Down = CLAMP(i4Upper + i4Height, 0, GRID_H);

	pthread_mutex_lock(&handle->CmdMutex);
	handle->strAEStat.strWins[idx].u4StartX = i4Left;
	handle->strAEStat.strWins[idx].u4StartY = i4Upper;
	handle->strAEStat.strWins[idx].u4EndX = i4Right - 1;
	handle->strAEStat.strWins[idx].u4EndY = i4Down - 1;
	handle->strAEStat.strWins[idx].u4NumX = win.u4NumX;
	handle->strAEStat.strWins[idx].u4NumY = win.u4NumY;
	u4StepX = (i4Right - i4Left + win.u4NumX / 2) / win.u4NumX;
	u4StepY = (i4Down - i4Upper + win.u4NumY / 2) / win.u4NumY;

	for (u4W = 0; u4W < win.u4NumX; u4W++)
		handle->strAEStat.strWins[idx].u4StepX[u4W] = handle->strAEStat.strWins[idx].u4StartX + u4StepX * u4W;
	/* With a step that was rounded up, the last block can begin behind the window: leave it empty. */
	u4W--;
	handle->strAEStat.strWins[idx].u4StepX[u4W] = MIN(handle->strAEStat.strWins[idx].u4StepX[u4W],
							  handle->strAEStat.strWins[idx].u4EndX + 1);
	handle->strAEStat.strWins[idx].u4StepX[win.u4NumX] = handle->strAEStat.strWins[idx].u4EndX;
	for (u4H = 0; u4H < win.u4NumY; u4H++)
		handle->strAEStat.strWins[idx].u4StepY[u4H] = handle->strAEStat.strWins[idx].u4StartY + u4StepY * u4H;
	handle->strAEStat.strWins[idx].u4StepY[win.u4NumY] = handle->strAEStat.strWins[idx].u4EndY;

	handle->strAEStat.strWinCfg[idx].bEnable = 1;
	handle->strAEStat.strWinCfg[idx].u2Stawin_x_offset = handle->strAEStat.strWins[idx].u4StartX;
	handle->strAEStat.strWinCfg[idx].u2Stawin_x_size = i4Width;
	handle->strAEStat.strWinCfg[idx].u2Stawin_y_offset =
		(handle->strAEStat.strWins[idx].u4StartY * GRID_HW_H + GRID_H / 2) / GRID_H;
	handle->strAEStat.strWinCfg[idx].u2Stawin_y_size = (i4Height * GRID_HW_H + GRID_H / 2) / GRID_H;
	handle->isp->pHal_AE_SetSubWinCfg(handle->isp, idx, handle->strAEStat.strWinCfg[idx]);
	pthread_mutex_unlock(&handle->CmdMutex);

	handle->strAEStat.u4MaxLineNum = 0;
	for (i = 0; i < 2; i++) {
		if (handle->strAEStat.strWins[i].u4EndY > handle->strAEStat.u4MaxLineNum)
			handle->strAEStat.u4MaxLineNum = handle->strAEStat.strWins[i].u4EndY;
	}
	handle->isp->pHal_AE_SetIntLine(handle->isp, handle->strAEStat.u4MaxLineNum);
	return 0;
}

static int pAE_GetNumWin(cam_ae_handle_t *handle, int *num)
{
	*num = 2;
	return 0;
}

static int pAE_SetWindow(cam_ae_handle_t *handle, int x, int y, int width, int height)
{
	return 0;
}

static int pAE_SetTarget(cam_ae_handle_t *handle, INTP_LUT *target)
{
	if (target == NULL) {
		AE_ERR("Null!!\n");
		return -1;
	}
	pthread_mutex_lock(&handle->CmdMutex);
	handle->strTargetLut = *target;
	pthread_mutex_unlock(&handle->CmdMutex);
	AE_API("Num:%d, target[0]:%d, target[Num-1]\n", handle->strTargetLut.u2NumOfPoints,
	       handle->strTargetLut.i4Y[0]);
	return 0;
}

static int pAE_GetTarget(cam_ae_handle_t *handle, INTP_LUT *target)
{
	if (target == NULL)
		return -1;
	*target = handle->strTargetLut;
	AE_API("Num:%d, target[0]:%d, target[Num-1]\n", handle->strTargetLut.u2NumOfPoints,
	       handle->strTargetLut.i4Y[0]);
	return 0;
}

static int pAE_GetExpMode(cam_ae_handle_t *handle, AE_EXP_MODE *mode)
{
	AE_API("mode:%d\n", handle->eExpMode);
	*mode = handle->eExpMode;
	return 0;
}

static int pAE_SetExpMode(cam_ae_handle_t *handle, AE_EXP_MODE mode)
{
	AE_API("mode:%d\n", mode);
	pthread_mutex_lock(&handle->CmdMutex);
	handle->eExpMode = mode;
	handle->bForceReCal = TRUE;
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAE_SetOpMode(cam_ae_handle_t *handle, AE_OP_MODE mode)
{
	handle->eOpMode = mode;
	return 0;
}

static int pAE_SetSV(cam_ae_handle_t *handle, u32 u4ISO)
{
	handle->user_setting.strApexExpo.i4SSVxBASE = GAIN2SV(handle->strCaliData.u4ISO100Gain * u4ISO / 100);
	handle->user_setting.strApexExpo.i4DSVxBASE = 0;
	handle->user_setting_changed = TRUE;
	return 0;
}

static int pAE_GetSV(cam_ae_handle_t *handle, u32 *u4ISO)
{
	*u4ISO = (SV2GAIN(handle->strCurExpo.i4SSVxBASE + handle->strCurExpo.i4DSVxBASE) * 100 +
		  handle->strCaliData.u4ISO100Gain / 2) / handle->strCaliData.u4ISO100Gain;
	return 0;
}

static int pAE_SetTV(cam_ae_handle_t *handle, u32 u4US)
{
	handle->user_setting.strApexExpo.i4TVxBASE = US2TV(u4US);
	handle->user_setting_changed = TRUE;
	return 0;
}

static int pAE_GetTV(cam_ae_handle_t *handle, u32 *u4US)
{
	*u4US = TV2US(handle->strCurExpo.i4TVxBASE);
	return 0;
}

static int pAE_SetAV(cam_ae_handle_t *handle, u32 u4FNx10)
{
	handle->user_setting.strApexExpo.i4AVxBASE = FN2AV(u4FNx10);
	handle->user_setting_changed = TRUE;
	return 0;
}

static int pAE_GetAV(cam_ae_handle_t *handle, u32 *u4FNx10)
{
	*u4FNx10 = AV2FN(handle->strCurExpo.i4AVxBASE);
	return 0;
}

static int pAE_GetManualExpo(cam_ae_handle_t *handle, u32 *u4FNx10, u32 *u4ISO, u32 *u4US)
{
	*u4FNx10 = AV2FN(handle->user_setting.strApexExpo.i4AVxBASE);
	*u4US = TV2US(handle->user_setting.strApexExpo.i4TVxBASE);
	*u4ISO = SV2GAIN(handle->user_setting.strApexExpo.i4SSVxBASE +
			 handle->user_setting.strApexExpo.i4DSVxBASE);
	AE_API("%d/%d/%d\n", *u4FNx10, *u4ISO, *u4US);
	return 0;
}

static int pAE_SetManualExpo(cam_ae_handle_t *handle, u32 u4FNx10, u32 u4ISO, u32 u4US)
{
	handle->user_setting.strApexExpo.i4AVxBASE = FN2AV(u4FNx10);
	handle->user_setting.strApexExpo.i4TVxBASE = US2TV(u4US);
	handle->user_setting.strApexExpo.i4SSVxBASE = GAIN2SV(handle->strCaliData.u4ISO100Gain * u4ISO / 100);
	handle->user_setting.strApexExpo.i4DSVxBASE = 0;
	handle->user_setting_changed = TRUE;
	AE_DBG(DBG_API, "[%s]\n", __FUNCTION__);
	return 0;
}

static int pAE_GetCurExpo(cam_ae_handle_t *handle, u32 *u4FNx10, u32 *u4ISO, u32 *u4US)
{
	*u4FNx10 = AV2FN(handle->strCurExpo.i4AVxBASE);
	*u4ISO = SV2GAIN(handle->strCurExpo.i4SSVxBASE + handle->strCurExpo.i4DSVxBASE) * 100 /
		 handle->strCaliData.u4ISO100Gain;
	*u4US = TV2US(handle->strCurExpo.i4TVxBASE);
	AE_DBG(DBG_API, "[%s]\n", __FUNCTION__);
	return 0;
}

static int pAE_GetManualExpoWGain(cam_ae_handle_t *handle, u32 *u4FNx10, u32 *u4SensorGain,
			   u32 *u4ISPGain, u32 *u4US)
{
	*u4FNx10 = handle->user_setting.strPlainExpo.u4FNx10;
	*u4ISPGain = handle->user_setting.strPlainExpo.u4ISPGain;
	*u4SensorGain = handle->user_setting.strPlainExpo.u4SensorGain;
	*u4US = handle->user_setting.strPlainExpo.u4USec;
	AE_API("FN:%d, SG:%d, DG:%d, US:%d\n", *u4FNx10, *u4SensorGain, *u4ISPGain, *u4US);
	return 0;
}

static int pAE_SetManualExpoWGain(cam_ae_handle_t *handle, u32 u4FNx10, u32 u4SensorGain,
			   u32 u4ISPGain, u32 u4US)
{
	if (u4SensorGain >= handle->strExpoVal.u4HWSensorMinGain &&
	    u4SensorGain <= handle->strExpoVal.u4HWSensorMaxGain &&
	    u4US >= handle->strExpoVal.u4HWSensorMinUS &&
	    u4US <= handle->strExpoVal.u4HWSensorMaxUS) {
		AE_MANUAL_PLAIN_EXP strPlainExpo = {
			.u4FNx10 = u4FNx10,
			.u4SensorGain = u4SensorGain,
			.u4ISPGain = u4ISPGain,
			.u4USec = u4US,
		};
		u32 u4TotalGain;

		handle->user_setting.strPlainExpo = strPlainExpo;
		handle->user_setting.strApexExpo.i4AVxBASE = FN2AV(u4FNx10);
		handle->user_setting.strApexExpo.i4TVxBASE = US2TV(u4US);
		u4TotalGain = (u4SensorGain * u4ISPGain + 512) >> 10;
		handle->user_setting.strApexExpo.i4SSVxBASE = GAIN2SV(u4SensorGain);
		handle->user_setting.strApexExpo.i4DSVxBASE =
			GAIN2SV(u4TotalGain) - handle->user_setting.strApexExpo.i4SSVxBASE;
		handle->user_setting_changed = TRUE;
		AE_API("FN:%d, SG:%d, DG:%d, US:%d, ATSD:%d/%d/%d/%d\n", u4FNx10, u4SensorGain,
		       u4ISPGain, u4US, (int)handle->user_setting.strApexExpo.i4AVxBASE,
		       (int)handle->user_setting.strApexExpo.i4TVxBASE,
		       (int)handle->user_setting.strApexExpo.i4SSVxBASE,
		       (int)handle->user_setting.strApexExpo.i4DSVxBASE);
		return 0;
	}
	AE_ERR("Gain/Shutter Min-Max: %d/%d, %d/%d, FN:%d, SG:%d, DG:%d, US:%d\n",
	       handle->strExpoVal.u4HWSensorMinGain, handle->strExpoVal.u4HWSensorMaxGain,
	       handle->strExpoVal.u4HWSensorMinUS, handle->strExpoVal.u4HWSensorMaxUS,
	       u4FNx10, u4SensorGain, u4ISPGain, u4US);
	return -1;
}

static int pAE_GetCurExpoWGain(cam_ae_handle_t *handle, u32 *u4FNx10, u32 *u4SensorGain,
			u32 *u4ISPGain, u32 *u4US)
{
	if (handle->isp->isp_drv->isp8_cfg->reg_hist_ir_en) {
		*u4FNx10 = handle->strExpoVal.u4Fnx10;
		*u4SensorGain = handle->strExpoVal.u4SensorGain;
		*u4ISPGain = handle->strExpoVal.u4ISPGain;
		*u4US = handle->strExpoVal.u4SensorUSec;
	} else {
		u32 u4Total;

		*u4FNx10 = AV2FN(handle->strCurExpo.i4AVxBASE);
		u4Total = SV2GAIN(handle->strCurExpo.i4SSVxBASE + handle->strCurExpo.i4DSVxBASE);
		*u4SensorGain = SV2GAIN(handle->strCurExpo.i4SSVxBASE);
		*u4ISPGain = u4Total * GAIN_1X / *u4SensorGain;
		*u4US = TV2US(handle->strCurExpo.i4TVxBASE);
	}
	AE_API("FN:%d, SG:%d, DG:%d, US:%d\n", *u4FNx10, *u4SensorGain, *u4ISPGain, *u4US);
	return 0;
}

static int pAE_GetEVComp(cam_ae_handle_t *handle, s32 *i4EV)
{
	*i4EV = handle->user_setting.i4EVComp;
	AE_API("EV:%d\n", (int)*i4EV);
	return 0;
}

static int pAE_SetEVComp(cam_ae_handle_t *handle, s32 i4EV)
{
	handle->user_setting.i4EVComp = i4EV;
	handle->user_setting_changed = TRUE;
	AE_API("%d\n", (int)i4EV);
	return 0;
}

static int pAE_GetEVGrad(cam_ae_handle_t *handle, u32 *grad)
{
	*grad = handle->user_setting.u4EVCompGrad;
	AE_API("Grad:%d\n", *grad);
	return 0;
}

static int pAE_SetEVGrad(cam_ae_handle_t *handle, u32 grad)
{
	grad = CLAMP(grad, 1, 20);
	handle->user_setting.u4EVCompGrad = grad;
	handle->user_setting_changed = TRUE;
	AE_API("grad:%d\n", grad);
	return 0;
}

static int pAE_SetCaliType(cam_ae_handle_t *handle, AE_CALI type)
{
	return 0;
}

static int pAE_GetMinMaxShutterUS(cam_ae_handle_t *handle, u32 *u4MinShutterUS, u32 *u4MaxShutterUS)
{
	*u4MinShutterUS = handle->strExpoVal.u4MinShutter;
	*u4MaxShutterUS = handle->strExpoVal.u4MaxShutter;
	AE_API("Min/Max:%d,%d\n", *u4MinShutterUS, *u4MaxShutterUS);
	return 0;
}

/* The point after the last one of the tables: the last one with a longer shutter time. */
static inline void pAE_AddLongShutterPoint(cam_ae_handle_t *handle, u32 u4MaxUSec)
{
	u32 u4Num = handle->strPlainExpoTbl.u4NumPoints;
	AE_EXPO_POINT *pLast = &handle->strPlainExpoTbl.ExpoTbl[u4Num - 1];
	AE_APEX_EXPO *pPoint = &handle->strCurExpoTbl.Points[u4Num];

	pPoint->i4AVxBASE = FN2AV(pLast->u4FNumx10);
	pPoint->i4TVxBASE = US2TV(MAX(u4MaxUSec, pLast->u4USec));
	pPoint->i4SSVxBASE = GAIN2SV(pLast->u4SensorGain);
	pPoint->i4DSVxBASE = GAIN2SV(pLast->u4TotalGain) - pPoint->i4SSVxBASE;
	pPoint->i4BVxBASE = pPoint->i4AVxBASE + pPoint->i4TVxBASE - (pPoint->i4SSVxBASE + pPoint->i4DSVxBASE);
}

static int pAE_SetMinMaxShutterUS(cam_ae_handle_t *handle, u32 u4MinShutterUS, u32 u4MaxShutterUS)
{
	u32 u4MaxUSec = ((handle->u4CurFPS >> 1) + 1000000000) / handle->u4CurFPS;

	if (handle->eFPSCtrl == eFPS_FLOAT_WO_STEP) {
		pAE_AddLongShutterPoint(handle, u4MaxShutterUS);
	} else if (u4MaxShutterUS > u4MaxUSec) {
		AE_ERR("MaxShutter larger than FPS! use Max:%d", u4MaxUSec);
		u4MaxShutterUS = u4MaxUSec;
	}

	pthread_mutex_lock(&handle->CmdMutex);
	handle->strExpoVal.u4MinShutter = u4MinShutterUS;
	handle->strExpoVal.u4MaxShutter = u4MaxShutterUS;
	handle->bForceReCal = TRUE;
	pthread_mutex_unlock(&handle->CmdMutex);
	AE_API("Min/Max:%d,%d\n", u4MinShutterUS, u4MaxShutterUS);
	return 0;
}

static int pAE_GetMinMaxAperture(cam_ae_handle_t *handle, u32 *u4MinAperture, u32 *u4MaxAperture)
{
	*u4MinAperture = handle->strExpoVal.u4HWMinAperture;
	*u4MaxAperture = handle->strExpoVal.u4HWMaxAperture;
	AE_API("Min/Max:%d,%d\n", *u4MinAperture, *u4MaxAperture);
	return 0;
}

static inline u32 pAE_GetExpTblMaxIdx(cam_ae_handle_t *handle)
{
	switch (handle->eScene) {
	case AE_SCENE_NIGHT:
	case AE_SCENE_FIREWORKS:
		return handle->strCurExpoTbl.u4NumPoints;
	default:
		return handle->strCurExpoTbl.u4NumPoints - handle->u4NightSceneExtNum;
	}
}

#define TBL_FN(n) AV2FN(handle->strCurExpoTbl.Points[n].i4AVxBASE)

static int pAE_SetMinMaxAperture(cam_ae_handle_t *handle, u32 u4MinAperture, u32 u4MaxAperture)
{
	u32 u4NumPoints;

	if (u4MinAperture < 10) {
		AE_ERR("Aperture limited to 10, input:%d\n", u4MinAperture);
		u4MinAperture = 10;
	}
	if (u4MinAperture > 220) {
		AE_ERR("Aperture limited to 220, input:%d\n", u4MinAperture);
		u4MinAperture = 220;
	}
	if (u4MaxAperture < 10) {
		AE_ERR("Aperture limited to 10, input:%d\n", u4MaxAperture);
		u4MaxAperture = 10;
	}
	if (u4MaxAperture > 220) {
		AE_ERR("Aperture limited to 220, input:%d\n", u4MaxAperture);
		u4MaxAperture = 220;
	}

	u4NumPoints = pAE_GetExpTblMaxIdx(handle);
	u4MinAperture = CLAMP(u4MinAperture, TBL_FN(u4NumPoints - 1), TBL_FN(0));
	/* Keeps the lower limit for both; u4MaxAperture is not used. */
	u4MaxAperture = CLAMP(u4MinAperture, TBL_FN(u4NumPoints - 1), TBL_FN(0));

	pthread_mutex_lock(&handle->CmdMutex);
	handle->strExpoVal.u4HWMinAperture = u4MinAperture;
	handle->strExpoVal.u4HWMaxAperture = u4MaxAperture;
	handle->bForceReCal = TRUE;
	pthread_mutex_unlock(&handle->CmdMutex);
	AE_API("Min/Max:%d,%d\n", u4MinAperture, u4MaxAperture);
	return 0;
}

static int pAE_GetMaxGains(cam_ae_handle_t *handle, u32 *u4MaxISPGain, u32 *u4MaxSensorGain)
{
	*u4MaxISPGain = handle->strExpoVal.u4MaxISPGain;
	*u4MaxSensorGain = handle->strExpoVal.u4MaxSensorGain;
	AE_API("ISP/Sensor:%d,%d\n", *u4MaxISPGain, *u4MaxSensorGain);
	return 0;
}

static int pAE_SetMaxGains(cam_ae_handle_t *handle, u32 u4MaxISPGain, u32 u4MaxSensorGain)
{
	if (u4MaxISPGain < GAIN_1X) {
		AE_ERR("gain limited to 1024, input:%d\n", u4MaxISPGain);
		u4MaxISPGain = GAIN_1X;
	}
	if (u4MaxSensorGain < GAIN_1X) {
		AE_ERR("gain limited to 1024, input:%d\n", u4MaxSensorGain);
		u4MaxSensorGain = GAIN_1X;
	}
	if (u4MaxISPGain > handle->strExpoVal.u4HWISPMaxGain) {
		AE_ERR("u4MaxISPGain > HW:%d\n", handle->strExpoVal.u4HWISPMaxGain);
		u4MaxISPGain = handle->strExpoVal.u4HWISPMaxGain;
	}
	if (u4MaxSensorGain > handle->strExpoVal.u4HWSensorMaxGain) {
		AE_ERR("u4MaxSensorGain > HW:%d\n", handle->strExpoVal.u4HWSensorMaxGain);
		u4MaxSensorGain = handle->strExpoVal.u4HWSensorMaxGain;
	}

	pthread_mutex_lock(&handle->CmdMutex);
	handle->strExpoVal.u4MaxISPGain = u4MaxISPGain;
	handle->strExpoVal.u4MaxSensorGain = u4MaxSensorGain;
	handle->bForceReCal = TRUE;
	pthread_mutex_unlock(&handle->CmdMutex);
	AE_API("Max ISP/Sensor:%d,%d\n", u4MaxISPGain, u4MaxSensorGain);
	return 0;
}

static int pAE_GetMinGains(cam_ae_handle_t *handle, u32 *u4MinISPGain, u32 *u4MinSensorGain)
{
	*u4MinISPGain = handle->strExpoVal.u4MinISPGain;
	*u4MinSensorGain = handle->strExpoVal.u4MinSensorGain;
	AE_API("ISP/Sensor:%d,%d\n", *u4MinISPGain, *u4MinSensorGain);
	return 0;
}

static int pAE_SetMinGains(cam_ae_handle_t *handle, u32 u4MinISPGain, u32 u4MinSensorGain)
{
	if (u4MinISPGain < GAIN_1X) {
		AE_ERR("gain limited to 1024, input:%d\n", u4MinISPGain);
		u4MinISPGain = GAIN_1X;
	}
	if (u4MinSensorGain < GAIN_1X) {
		AE_ERR("gain limited to 1024, input:%d\n", u4MinSensorGain);
		u4MinSensorGain = GAIN_1X;
	}
	if (u4MinISPGain > handle->strExpoVal.u4HWISPMaxGain) {
		AE_ERR("u4MinISPGain > HW:%d\n", handle->strExpoVal.u4HWISPMaxGain);
		u4MinISPGain = handle->strExpoVal.u4HWISPMaxGain;
	}
	if (u4MinSensorGain > handle->strExpoVal.u4HWSensorMaxGain) {
		AE_ERR("u4MinSensorGain > HW:%d\n", handle->strExpoVal.u4HWSensorMaxGain);
		u4MinSensorGain = handle->strExpoVal.u4HWSensorMaxGain;
	}

	pthread_mutex_lock(&handle->CmdMutex);
	handle->strExpoVal.u4MinISPGain = u4MinISPGain;
	handle->strExpoVal.u4MinSensorGain = u4MinSensorGain;
	handle->bForceReCal = TRUE;
	pthread_mutex_unlock(&handle->CmdMutex);
	AE_API("ISP/Sensor:%d,%d\n", u4MinISPGain, u4MinSensorGain);
	return 0;
}

static int pAE_SetLongShutterLVx10Thd(cam_ae_handle_t *handle, u32 u4LVx10)
{
	handle->u4LongShutterLVx10Thd = MIN(u4LVx10, 255);
	AE_API("LongShutterLVx10Thd:%d, Recommend Min/Max:%d,%d\n", u4LVx10, 0, 255);
	return 0;
}

static int pAE_GetLongShutterLVx10Thd(cam_ae_handle_t *handle, u32 *u4LVx10)
{
	*u4LVx10 = handle->u4LongShutterLVx10Thd;
	AE_API("LongShutterLVx10Thd:%d\n", *u4LVx10);
	return 0;
}

#define EV_TARGET(target) ((target) * pow(2, handle->i4EVCompValue / APEX_BASE))

static bool pAE_isConverged(cam_ae_handle_t *handle)
{
	bool result = FALSE;
	bool bShortShutter;
	u32 u4Upper, u4Lower;
	s32 i4SSThd = 0;
	bool resultA, resultB;
	u8 RGBIRIntoStableThd = 5;
	u8 RGBIROutStableThd = 10;
	u32 u4Target = handle->u4SceneTarget;

	if (handle->i4EVCompValue != 0)
		u4Target = EV_TARGET(u4Target) > 255 ? 255 : EV_TARGET(u4Target);

	bShortShutter = handle->i4CurBV >= 9 * 16384;
	i4SSThd = bShortShutter ? 3 : 0;

	u4Upper = u4Target + (handle->bStable == TRUE ? handle->u2ConvOutStableThd : handle->u2ConvIntoStableThd) + i4SSThd;
	u4Lower = u4Target - (handle->bStable == TRUE ? handle->u2ConvOutStableThd : handle->u2ConvIntoStableThd) - i4SSThd;
	u4Upper = MIN(u4Upper, 255);
	u4Lower = MAX((s32)u4Lower, 1);
	if (handle->u4CurY <= u4Upper && handle->u4CurY >= u4Lower)
		result = TRUE;

	if (handle->isp->isp_drv->isp8_cfg->reg_hist_ir_en) {
		s32 i4Thd = handle->bStable == TRUE ? RGBIROutStableThd : RGBIRIntoStableThd;

		if (handle->strToneBalance.u4StsIRTop > handle->u2IRMaxLimit + i4Thd)
			resultA = FALSE;
		else if (handle->strToneBalance.u4StsIRTop < handle->u2IRMaxLimit - i4Thd)
			resultA = handle->u2IRFeedBakckRatio >= 9500;
		else
			resultA = TRUE;

		if (handle->strToneBalance.u4StsIRTop + handle->strToneBalance.u4StsRGBRawTop >
		    handle->u2TotalMaxLimit + i4Thd)
			resultB = FALSE;
		else if (handle->strToneBalance.u4StsIRTop + handle->strToneBalance.u4StsRGBRawTop <
			 handle->u2TotalMaxLimit - i4Thd)
			resultB = handle->u2IRFeedBakckRatio >= 9500;
		else
			resultB = TRUE;

		if (!resultA && !resultB)
			result = FALSE;
	}
	return result;
}

static bool pAE_isReachBoundary(cam_ae_handle_t *handle)
{
	AE_APEX_EXPO strMinBV = handle->strCurExpoTbl.Points[pAE_GetExpTblMaxIdx(handle) - 1];
	s32 i4PrevAV = handle->strPreExpo.i4AVxBASE;
	s32 i4PrevTV = handle->strPreExpo.i4TVxBASE;
	s32 i4PrevSV = handle->strPreExpo.i4SSVxBASE + handle->strPreExpo.i4DSVxBASE;
	s32 i4CurAV = handle->strCurExpo.i4AVxBASE;
	s32 i4CurTV = handle->strCurExpo.i4TVxBASE;
	s32 i4CurSV = handle->strCurExpo.i4SSVxBASE + handle->strCurExpo.i4DSVxBASE;
	s32 i4Tolerance = 16;
	bool bPrevCurEqual = i4PrevAV == i4CurAV && i4PrevTV == i4CurTV && i4PrevSV == i4CurSV;

	if (bPrevCurEqual) {
		if (ABS(handle->strCurExpo.i4BVxBASE - strMinBV.i4BVxBASE) <= i4Tolerance ||
		    ABS(handle->strCurExpo.i4BVxBASE - handle->strCurExpoTbl.MaxBV.i4BVxBASE) <= i4Tolerance)
			return TRUE;
	}
	return FALSE;
}

static bool pAE_isStable(cam_ae_handle_t *handle)
{
	return pAE_isConverged(handle) || pAE_isReachBoundary(handle);
}

static bool pAE_needFlash(cam_ae_handle_t *handle)
{
	return handle->strExpoVal.u4SensorUSec > 66666;
}

static int pAE_SetFlash(cam_ae_handle_t *handle, bool enable)
{
	handle->bFlashOn = enable;
	return 1;
}

static int pAE_Plain2Apex(cam_ae_handle_t *handle, AE_EV_CONV *pConv)
{
	double fFNum = pConv->strPlainExpo.u4FNumx10;
	double fUsec = pConv->strPlainExpo.u4ExpoUSec;
	double fISO = pConv->strPlainExpo.u4StdISO;
	s32 i4LVxBASE = (s32)(pConv->strPlainExpo.u4LVx10 * 16384 + 5) / 10;
	s32 i4AVxBASE = FN2AV(fFNum);
	s32 i4TVxBASE = US2TV(fUsec);
	s32 i4SVxBASE = ISO2SV(fISO);
	s32 i4BVxBASE = (pConv->strPlainExpo.u4LVx10 * 16384 + 5) / 10 - 5 * 16384;

	switch (pConv->eOption) {
	case AE_GEN_AV:
		if (pConv->bRefLV == TRUE)
			i4SVxBASE = i4LVxBASE - i4BVxBASE;
		i4AVxBASE = i4BVxBASE + i4SVxBASE - i4TVxBASE;
		break;
	case AE_GEN_TV:
		if (pConv->bRefLV == TRUE)
			i4SVxBASE = i4LVxBASE - i4BVxBASE;
		i4TVxBASE = i4BVxBASE + i4SVxBASE - i4AVxBASE;
		break;
	case AE_GEN_SV:
		if (pConv->bRefLV == TRUE)
			i4TVxBASE = i4LVxBASE - i4AVxBASE;
		i4SVxBASE = i4AVxBASE + i4TVxBASE - i4BVxBASE;
		break;
	case AE_GEN_BV:
	case AE_GEN_ALL:
		break;
	}
	pConv->strApexExpo.i4AVxBASE = i4AVxBASE;
	pConv->strApexExpo.i4TVxBASE = i4TVxBASE;
	pConv->strApexExpo.i4SSVxBASE = i4SVxBASE;
	pConv->strApexExpo.i4DSVxBASE = 0;
	pConv->strApexExpo.i4BVxBASE = i4BVxBASE;
	return 0;
}

static int pAE_Apex2Plain(cam_ae_handle_t *handle, AE_EV_CONV *pConv)
{
	double fAVxBASE = pConv->strApexExpo.i4AVxBASE;
	double fTVxBASE = pConv->strApexExpo.i4TVxBASE;
	double fSVxBASE = pConv->strApexExpo.i4SSVxBASE;
	double fBVxBASE = pConv->strApexExpo.i4BVxBASE;

	pConv->strPlainExpo.u4FNumx10 = AV2FN(fAVxBASE);
	pConv->strPlainExpo.u4ExpoUSec = TV2US(fTVxBASE);
	pConv->strPlainExpo.u4StdISO = SV2ISO(fSVxBASE) + 0.5;
	pConv->strPlainExpo.u4LVx10 = (fBVxBASE + 5 * APEX_BASE) * 10.0 / APEX_BASE + 0.5;
	return 0;
}

static u32 pAE_GetLumY(cam_ae_handle_t *handle)
{
	AE_API("%d\n", handle->u4CurY);
	return handle->u4CurY;
}

static u32 pAE_GetAvgY(cam_ae_handle_t *handle)
{
	AE_API("%d\n", handle->u4AvgY);
	return handle->u4AvgY;
}

static u32 pAE_GetHist(cam_ae_handle_t *handle, u32 *pHist128)
{
	int i;

	if (handle->pAEStatis) {
		for (i = 0; i < 128; i++)
			pHist128[i] = handle->pAEStatis->Hist1.u2HistY[i];
		AE_API("pHist128[0]:%d, pHist128[16]:%d, pHist128[32]:%d, pHist128[64]:%d\n",
		       pHist128[0], pHist128[16], pHist128[32], pHist128[64]);
	}
	return 0;
}

static u32 pAE_GetFFPS(cam_ae_handle_t *handle, int path)
{
	u32 u4FPS = handle->u4CurFPS;

	AE_API("FPS:%d\n", u4FPS);
	return u4FPS;
}

/* Scales the shutter times so that the longest one fits u4FPS (x1000). */
static inline int pAE_DoPlainTblConvByFPS(AE_EXPO_TBL *pPlainTbl, u32 u4FPS)
{
	u32 u4NewMaxUSec;
	u32 u4Factor;
	u32 u4TblMaxUSec;
	int i;

	if (pPlainTbl->u4NumPoints == 0) {
		AE_ERR("Null plain table, u4NumPoints:0\n");
		return 0;
	}
	u4TblMaxUSec = pPlainTbl->ExpoTbl[pPlainTbl->u4NumPoints - 1].u4USec;
	u4NewMaxUSec = 1000000000 / u4FPS;
	u4Factor = (u4NewMaxUSec * 1024 + (u4TblMaxUSec >> 1)) / MAX(u4TblMaxUSec, 1);
	if (u4TblMaxUSec == 0) {
		AE_ERR("Last USec is :%d\n", u4TblMaxUSec);
		return 0;
	}
	for (i = 1; i < pPlainTbl->u4NumPoints; i++)
		pPlainTbl->ExpoTbl[i].u4USec = MAX((pPlainTbl->ExpoTbl[i].u4USec * u4Factor + 512) >> 10, 1);
	pPlainTbl->u4MaxUSec = pPlainTbl->ExpoTbl[pPlainTbl->u4NumPoints - 1].u4USec;
	pPlainTbl->u4MinUSec = pPlainTbl->ExpoTbl[0].u4USec;
	return 0;
}

static int pAE_SetFFPS(cam_ae_handle_t *handle, AE_FPS_CTRL eCtrl, u32 fps)
{
	int ret;

	if (fps == 0) {
		AE_ERR("FPS should not \"0\"!! \n");
		return -1;
	}
	if (handle->eFPSCtrl == eFPS_FIX) {
		ret = handle->sensor->sen_ctl.sen_SetFPS(handle->sensor, 1, fps);
		if (ret != -1 && handle->strPlainExpoTbl.u4NumPoints != 0 && fps >= 1000) {
			AE_EXPO_TBL strFPSPlainTbl;

			handle->u4CurFPS = fps;
			strFPSPlainTbl = handle->strPlainExpoTbl;
			pAE_DoPlainTblConvByFPS(&strFPSPlainTbl, fps);
			handle->strExpoVal.u4MinShutter = strFPSPlainTbl.u4MinUSec;
			handle->strExpoVal.u4MaxShutter = strFPSPlainTbl.u4MaxUSec;
			pthread_mutex_lock(&handle->CmdMutex);
			pAE_ConvExpoTbl(&handle->strCurExpoTbl, &strFPSPlainTbl);
			handle->bForceReCal = TRUE;
			pthread_mutex_unlock(&handle->CmdMutex);
		} else {
			AE_ERR("FPS out of range:%d OR PlainTablEntry:%d\n", fps,
			       handle->strPlainExpoTbl.u4NumPoints);
		}
	} else {
		ret = handle->sensor->sen_ctl.sen_SetFPS(handle->sensor, 1, fps);
		if (ret != -1 && handle->strPlainExpoTbl.u4NumPoints != 0 && fps >= 1000) {
			handle->u4CurFPS = fps;
			handle->u4FPSGetFromSetFFPS = fps;
			handle->bForceReCal = TRUE;
		}
		AE_API("Err eCtrl:%d, FPS:%d\n", handle->eFPSCtrl, fps);
	}
	return 0;
}

static int pAE_GetISO(cam_ae_handle_t *handle, u32 *iso)
{
	*iso = (SV2GAIN(handle->strCurExpo.i4SSVxBASE + handle->strCurExpo.i4DSVxBASE) * 100 +
		handle->strCaliData.u4ISO100Gain / 2) / handle->strCaliData.u4ISO100Gain;
	return 0;
}

static int pAE_SetISO(cam_ae_handle_t *handle, bool auto_en, u32 iso)
{
	if (!auto_en) {
		pAE_SetSV(handle, iso);
		pAE_SetExpMode(handle, AE_MODE_SV);
	} else {
		pAE_SetExpMode(handle, AE_MODE_A);
	}
	return 0;
}

static int pAE_GetGain(cam_ae_handle_t *handle, u32 *gain)
{
	*gain = handle->u4AppliedGain;
	return 0;
}

static int pAE_SetGain(cam_ae_handle_t *handle, u32 gain)
{
	s32 i4SV = GAIN2SV(CLAMP(gain, 1024, 12800));

	handle->user_setting.strApexExpo.i4SSVxBASE = i4SV;
	handle->user_setting.strApexExpo.i4DSVxBASE = 0;
	handle->user_setting_changed = TRUE;
	return 0;
}

static int pAE_GetFlicker(cam_ae_handle_t *handle, AE_BANDING *bs)
{
	*bs = handle->eFlicker;
	AE_API("BS:%d\n", *bs);
	return 0;
}

static int pAE_SetFlicker(cam_ae_handle_t *handle, AE_BANDING bs)
{
	handle->user_setting.eFlicker = bs;
	handle->user_setting_changed = TRUE;
	AE_API("BS:%d\n", bs);
	return 0;
}

static int pAE_SetFlickerMode(cam_ae_handle_t *handle, AE_FLICKER_MODE mode)
{
	handle->user_setting.eFlickerMode = MIN(mode, AE_FLICKER_MANUAL);
	handle->user_setting_changed = TRUE;
	AE_API("mode:%d\n", mode);
	return 0;
}

static int pAE_GetFlickerMode(cam_ae_handle_t *handle, AE_FLICKER_MODE *mode)
{
	*mode = handle->user_setting.eFlickerMode;
	AE_API("mode:%d\n", *mode);
	return 0;
}

static u32 pAE_GetSV2Gain(cam_ae_handle_t *handle, s32 u4SVxBASE)
{
	return SV2GAIN(u4SVxBASE);
}

static u32 pAE_GetISO2Gain(cam_ae_handle_t *handle, u32 u4ISO)
{
	double fSVxBASE = ISO2SV(u4ISO);

	return pAE_GetSV2Gain(handle, fSVxBASE);
}

static u32 pAE_GetTV2USec(cam_ae_handle_t *handle, s32 i4TVxBASE)
{
	return TV2US(i4TVxBASE);
}

static inline s32 pAE_GetBV(cam_ae_handle_t *handle, AE_APEX_EXPO strExpo, u32 u4AvgY)
{
	s32 i4StdTV = strExpo.i4TVxBASE;
	s32 i4StdSV = strExpo.i4SSVxBASE + strExpo.i4DSVxBASE;
	s32 i4StdAV = strExpo.i4AVxBASE;
	s32 i4YEvDiff = Log2LumxBASE[u4AvgY] - 90624 - 382;
	s32 i4AVDiff = FN2AV(handle->strCaliData.u4ModuleFN) -
		       handle->strCurExpoTbl.Points[handle->strCurExpoTbl.u4NumPoints - 1].i4AVxBASE;
	s32 i4StdBVxBASE = i4StdAV + i4StdTV - i4StdSV;

	return handle->strCaliData.i4BVOffset - i4AVDiff + i4StdBVxBASE + i4YEvDiff;
}

#define BV2LVx10(bv) (((bv) * 10 + 8192) / 16384 + 50)

static u32 pAE_GetLV(cam_ae_handle_t *handle, AE_APEX_EXPO expo)
{
	return CLAMP(BV2LVx10(pAE_GetBV(handle, expo, handle->u4AvgY)), 0, 200);
}

static u32 pAE_GetCurLV(cam_ae_handle_t *handle)
{
	return pAE_GetLV(handle, handle->strCurExpo);
}

static s32 pAE_GetCurBV(cam_ae_handle_t *handle)
{
	return pAE_GetBV(handle, handle->strCurExpo, handle->u4AvgY);
}

static int pAE_GetAEWinWgtType(cam_ae_handle_t *handle, AE_WIN_WGT *wght)
{
	*wght = handle->user_setting.eWinWght;
	AE_API("Type:%d\n", *wght);
	return 0;
}

static int pAE_SetAEWinWgtType(cam_ae_handle_t *handle, AE_WIN_WGT wght)
{
	handle->user_setting.eWinWght = MIN(wght, AE_WGT_END - 1);
	handle->user_setting_changed = TRUE;
	AE_API("Type:%d\n", wght);
	return 0;
}

static int pAE_GetAEWinWgt(cam_ae_handle_t *handle, AE_WIN_WGT wght, u32 *pWghtTbl)
{
	if (pWghtTbl != NULL)
		memcpy(pWghtTbl, handle->u4Wghts[wght], sizeof(handle->u4Wghts[wght]));
	AE_API("\n");
	return 0;
}

static int pAE_SetAEWinWgt(cam_ae_handle_t *handle, AE_WIN_WGT wght, u32 *pWghtTbl)
{
	u64 u8Sum = 0;
	u8 pMsgBuf[160] = { 0 };
	int i, j;

	AE_API("---------s-------------\n");
	for (i = 0; i < 32; i++) {
		memset(pMsgBuf, 0, sizeof(pMsgBuf));
		for (j = 0; j < 32; j++) {
			sprintf((char *)pMsgBuf + strlen((char *)pMsgBuf), "%03d ", pWghtTbl[i * 32 + j]);
			u8Sum += pWghtTbl[i * 32 + j];
		}
		AE_DBG(DBG_API, "%s\n", pMsgBuf);
	}
	AE_API("---------e-------------\n");

	if (u8Sum == 0) {
		AE_ERR("Weighting table should not be zero!\n");
		return -1;
	}
	handle->user_setting.eChangeWinWght = MIN(wght, AE_WGT_END - 1);
	memcpy(handle->user_setting.u4Wghts, pWghtTbl, sizeof(handle->user_setting.u4Wghts));
	handle->user_setting_changed = TRUE;
	return 0;
}

static int compare(const void *a, const void *b)
{
	int c = *(const int *)a;
	int d = *(const int *)b;

	if (c < d)
		return -1;
	else if (c == d)
		return 0;
	else
		return 1;
}

static int pAE_GetMV(cam_ae_handle_t *handle, s32 *i4Vectors)
{
	int j, i;

	if (i4Vectors == NULL)
		return -1;
	for (i = 0; i < handle->u4GridNum; i++) {
		for (j = 0; j < handle->u4GridNum; j++) {
			i4Vectors[(i * handle->u4GridNum + j) * 4] = handle->strCurProj.i4XVector[i][j];
			i4Vectors[(i * handle->u4GridNum + j) * 4 + 1] = handle->strCurProj.uXVectorConf[i][j];
			i4Vectors[(i * handle->u4GridNum + j) * 4 + 2] = handle->strCurProj.i4YVector[i][j];
			i4Vectors[(i * handle->u4GridNum + j) * 4 + 3] = handle->strCurProj.uYVectorConf[i][j];
		}
	}
	return 0;
}

static int pAE_GetAvgRGB(cam_ae_handle_t *handle, u8 *pRGB)
{
	u32 u4PlaneSize = GRID_W * GRID_H;
	int j, i;

	if (pRGB == NULL)
		return -1;
	for (j = 0; j < GRID_H; j++) {
		for (i = 0; i < GRID_W; i++) {
			u32 idx = j * GRID_W + i;
			pRGB[idx] = handle->pAEStatis->Avgs[idx].uAvgR;
			pRGB[idx + u4PlaneSize] = handle->pAEStatis->Avgs[idx].uAvgG;
			pRGB[idx + u4PlaneSize * 2] = handle->pAEStatis->Avgs[idx].uAvgB;
		}
	}
	return 0;
}

int pAE_DoCDF(cam_ae_handle_t *handle, AE_HIST_SPEC *pHistSpec)
{
	u8 sBuff[512];
	s32 i4BinIdx;
	u32 *pHist = pHistSpec->pHist;
	u32 u4Unit = pHistSpec->u4OutputBins / pHistSpec->u4InputBins;
	u32 u4BrightCDF = 0, u4BrightCDF_Y = 0;
	u32 u4DarkCDF = 0, u4DarkCDF_Y = 0;
	u32 u4TotalCnt = 0;

	for (i4BinIdx = 0; i4BinIdx < pHistSpec->u4InputBins; i4BinIdx++)
		u4TotalCnt += pHist[i4BinIdx];

	AE_DBG(DBG_HIST, "===============Bright=================\n");
	memset(sBuff, 0, sizeof(sBuff));
	for (i4BinIdx = pHistSpec->u4InputBins - 1; i4BinIdx >= 0; i4BinIdx--) {
		u4BrightCDF += pHist[i4BinIdx];
		u4BrightCDF_Y += pHist[i4BinIdx] * (i4BinIdx + 1) * u4Unit;
		sprintf((char *)sBuff + strlen((char *)sBuff), "[%03d]:%03d,%03d ", (int)i4BinIdx,
			u4BrightCDF * 1000 / u4TotalCnt, u4BrightCDF_Y / MAX(u4BrightCDF, 1));
		if ((i4BinIdx % 8) == 0) {
			AE_DBG(DBG_HIST, "%s\n", sBuff);
			memset(sBuff, 0, sizeof(sBuff));
		}
	}
	AE_DBG(DBG_HIST, "===============Dark================\n");
	for (i4BinIdx = 0; i4BinIdx < pHistSpec->u4InputBins; i4BinIdx++) {
		u4DarkCDF += pHist[i4BinIdx];
		u4DarkCDF_Y += pHist[i4BinIdx] * (i4BinIdx + 1) * u4Unit;
		sprintf((char *)sBuff + strlen((char *)sBuff), "[%03d]:%03d,%03d ", (int)i4BinIdx,
			u4DarkCDF * 1000 / u4TotalCnt, u4DarkCDF_Y / MAX(u4DarkCDF, 1));
		if (((i4BinIdx + 1) % 8) == 0) {
			AE_DBG(DBG_HIST, "%s\n", sBuff);
			memset(sBuff, 0, sizeof(sBuff));
		}
	}
	return 0;
}

int pAE_CalIRAvgIRTopIRIdx(cam_ae_handle_t *handle)
{
	AE_HIST_SPEC strHistSpec = { 0 };

	strHistSpec.pHist = handle->strAEStat.u4IRHist;
	strHistSpec.u4InputBins = 256;
	strHistSpec.u4OutputBins = 256;
	strHistSpec.eHistOp = AE_HIST_OP_ACC_PCENT;
	strHistSpec.eStartPoint = AE_TONE_BRIGHT;
	strHistSpec.bSkip = FALSE;
	strHistSpec.u4TotalPcentx10 = 1000;
	pAE_CalHistogram(handle, &strHistSpec);
	handle->u4AvgY_IR = strHistSpec.u4AvgY;

	strHistSpec.u4TotalPcentx10 = 1;
	pAE_CalHistogram(handle, &strHistSpec);
	handle->strToneBalance.u4StsIRTop = strHistSpec.u4AvgY;

	strHistSpec.pHist = handle->strAEStat.u4Hist[1];
	strHistSpec.u4InputBins = 128;
	strHistSpec.u4OutputBins = 256;
	strHistSpec.eHistOp = AE_HIST_OP_ACC_PCENT;
	strHistSpec.eStartPoint = AE_TONE_BRIGHT;
	strHistSpec.bSkip = FALSE;
	strHistSpec.u4TotalPcentx10 = 1;
	pAE_CalHistogram(handle, &strHistSpec);
	handle->strToneBalance.u4StsRGBRawTop = strHistSpec.u4AvgY * GAIN_1X / handle->strExpoVal.u4ISPGain;

	if (property_get_int("ae.debug.IRIdx.enable", 1)) {
		s32 IRSum = handle->u4AvgY_IR * 10000 - handle->i4_K1_Of_IR_Index_x10000;

		handle->u2IR_idx = ABS(IRSum) / handle->u2IRFeedBakckRatio;
	} else {
		handle->u2IR_idx = 0;
	}

	if (property_get_int("ae.debug.IRInfo.show", 0)) {
		AE_LOG("[%s]", __FUNCTION__);
		AE_LOG("IR index = %d\n", handle->u2IR_idx);
		AE_LOG("FeedBackRatio = %d\n", handle->u2IRFeedBakckRatio);
		AE_LOG("CurY = %d\n", handle->u4CurY);
		AE_LOG("Shutter = %d, SensorGain = %d, DigitalGain = %d\n", handle->strExpoVal.u4SensorUSec,
		       handle->strExpoVal.u4SensorGain, handle->strExpoVal.u4ISPGain);
		AE_LOG("IRAvgY = %d\n", handle->u4AvgY_IR);
		AE_LOG("IRTop / RGBTop(raw) / IRTop + RGBTop = %d / %d / %d\n",
		       handle->strToneBalance.u4StsIRTop, handle->strToneBalance.u4StsRGBRawTop,
		       handle->strToneBalance.u4StsIRTop + handle->strToneBalance.u4StsRGBRawTop);
		AE_LOG("Limit of IRTop / IRTop + RGBTop = %d / %d\n", handle->u2IRMaxLimit,
		       handle->u2TotalMaxLimit);
		AE_LOG("Limit(min) of FeedBackRatio = %d\n", handle->u2IRFeedBakckRatioMinLimit);
		AE_LOG("K1 of IRindex = %d\n", (int)handle->i4_K1_Of_IR_Index_x10000);
		AE_LOG("\r\n");
	}
	return 0;
}

/*
 * Sums the averages of w x h grid points from the point on. Both edges of a
 * window belong to it, so neighbours share a line of points.
 */
static inline void pAE_SumAvgs(const ISP_AE_AVGS *pAvgs, u32 w, u32 h, u32 *pSum)
{
	uint32x4_t vecR32 = vdupq_n_u32(0), vecG32 = vecR32, vecB32 = vecR32, vecY32 = vecR32;
	u32 u4R = 0, u4G = 0, u4B = 0, u4Y = 0;
	u32 i;

	for (; h; h--, pAvgs += GRID_W) {
		for (i = 0; i + 16 <= w; i += 16) {
			uint8x16x4_t vec = vld4q_u8(&pAvgs[i].uAvgR);

			vecR32 = vpadalq_u16(vecR32, vpaddlq_u8(vec.val[0]));
			vecG32 = vpadalq_u16(vecG32, vpaddlq_u8(vec.val[1]));
			vecB32 = vpadalq_u16(vecB32, vpaddlq_u8(vec.val[2]));
			vecY32 = vpadalq_u16(vecY32, vpaddlq_u8(vec.val[3]));
		}
		if (i + 8 <= w) {
			uint8x8x4_t vec = vld4_u8(&pAvgs[i].uAvgR);

			vecR32 = vaddw_u16(vecR32, vpaddl_u8(vec.val[0]));
			vecG32 = vaddw_u16(vecG32, vpaddl_u8(vec.val[1]));
			vecB32 = vaddw_u16(vecB32, vpaddl_u8(vec.val[2]));
			vecY32 = vaddw_u16(vecY32, vpaddl_u8(vec.val[3]));
			i += 8;
		}
		for (; i < w; i++) {
			u4R += pAvgs[i].uAvgR;
			u4G += pAvgs[i].uAvgG;
			u4B += pAvgs[i].uAvgB;
			u4Y += pAvgs[i].uAvgY;
		}
	}
#define VEC_SUM(v) (vgetq_lane_u32(v, 0) + vgetq_lane_u32(v, 1) + vgetq_lane_u32(v, 2) + vgetq_lane_u32(v, 3))
	pSum[0] = u4R + VEC_SUM(vecR32);
	pSum[1] = u4G + VEC_SUM(vecG32);
	pSum[2] = u4B + VEC_SUM(vecB32);
	pSum[3] = u4Y + VEC_SUM(vecY32);
}

static int pAE_CalLumY(cam_ae_handle_t *handle)
{
	static PROF_t strProf;
	bool bSimpleCalY = property_get_int("ae.debug.simpley", 0);
	bool bAlgoProfiling;
	ISP_AE_AVGS *pAvgs = NULL;
	u32 u4WinIdx, u4SWHIdx, u4SWWIdx;
	int i;

	handle->uDbgLevel = property_get_int("ae.debug.level", 0);
	bAlgoProfiling = (handle->uDbgLevel & DBG_PROFILING) != 0;
	if (bAlgoProfiling)
		pAE_Profiling(&strProf, "pAE_CalLumY");

	handle->isp->pHal_AE_GetStatsAddr(handle->isp, &pAvgs);
	memcpy(handle->strDRAMAEStatis.Avgs, pAvgs, sizeof(handle->strDRAMAEStatis.Avgs));
	handle->isp->pHal_HISTO_GetStats(handle->isp, &handle->strDRAMAEStatis.Hist1, 0);
	handle->isp->pHal_HISTO_GetStats(handle->isp, &handle->strDRAMAEStatis.Hist2, 1);
	handle->isp->pHal_RGBIR_GetStats(handle->isp, &handle->strDRAMAEStatis.HistIR);
	handle->pAEStatis = &handle->strDRAMAEStatis;

	for (i = 0; i < 40; i++) {
		handle->strAEStat.u4FlareHist[0][i] = handle->pAEStatis->Hist0.u2HistR[i];
		handle->strAEStat.u4FlareHist[1][i] = handle->pAEStatis->Hist0.u2HistG[i];
		handle->strAEStat.u4FlareHist[2][i] = handle->pAEStatis->Hist0.u2HistB[i];
	}

	if (bSimpleCalY == TRUE) {
		u32 u4Sum[4];

		for (u4WinIdx = 0; u4WinIdx < 2; u4WinIdx++) {
			memset(handle->strAEStat.strWins[u4WinIdx].u4BlockCnt, 0, sizeof(handle->strAEStat.strWins[u4WinIdx].u4BlockCnt));
			memset(handle->strAEStat.strWins[u4WinIdx].u4LumYSum, 0, sizeof(handle->strAEStat.strWins[u4WinIdx].u4LumYSum));
			memset(handle->strAEStat.strWins[u4WinIdx].u4R, 0, sizeof(handle->strAEStat.strWins[u4WinIdx].u4R));
			memset(handle->strAEStat.strWins[u4WinIdx].u4G, 0, sizeof(handle->strAEStat.strWins[u4WinIdx].u4G));
			memset(handle->strAEStat.strWins[u4WinIdx].u4B, 0, sizeof(handle->strAEStat.strWins[u4WinIdx].u4B));
		}
		memset(handle->strAEStat.u4Hist[1], 0, sizeof(handle->strAEStat.u4Hist[1]));
		pAE_SumAvgs(handle->pAEStatis->Avgs, GRID_W, GRID_H, u4Sum);
		handle->strAEStat.strWins[0].u4WghtY = (u4Sum[3] + GRID_W * GRID_H / 2) / (GRID_W * GRID_H);
		handle->strAEStat.strWins[0].u4AvgY = handle->strAEStat.strWins[0].u4WghtY;
	} else {
		for (u4WinIdx = 0; u4WinIdx < 2; u4WinIdx++) {
			AE_WIN_CFG *pWin = &handle->strAEStat.strWins[u4WinIdx];
			u32 u4NumX = pWin->u4NumX, u4NumY = pWin->u4NumY;
			u32 idx = 0;

			memset(pWin->u4BlockCnt, 0, sizeof(pWin->u4BlockCnt));
			memset(pWin->u4LumYSum, 0, sizeof(pWin->u4LumYSum));
			memset(pWin->u4R, 0, sizeof(pWin->u4R));
			memset(pWin->u4G, 0, sizeof(pWin->u4G));
			memset(pWin->u4B, 0, sizeof(pWin->u4B));
			for (u4SWHIdx = 0; u4SWHIdx < u4NumY; u4SWHIdx++) {
				u32 u4StartY = pWin->u4StepY[u4SWHIdx];
				u32 u4HWH = pWin->u4StepY[u4SWHIdx + 1] + 1 - u4StartY;

				for (u4SWWIdx = 0; u4SWWIdx < u4NumX; u4SWWIdx++, idx++) {
					u32 u4StartX = pWin->u4StepX[u4SWWIdx];
					u32 u4HWW = pWin->u4StepX[u4SWWIdx + 1] + 1 - u4StartX;
					u32 u4Sum[4] = { 0 };

					if (pWin->u4StepY[u4SWHIdx + 1] >= u4StartY)
						pAE_SumAvgs(&handle->pAEStatis->Avgs[u4StartY * GRID_W + u4StartX],
							    u4HWW, u4HWH, u4Sum);
					pWin->u4BlockCnt[idx] = u4HWW * u4HWH;
					pWin->u4R[idx] = u4Sum[0];
					pWin->u4G[idx] = u4Sum[1];
					pWin->u4B[idx] = u4Sum[2];
					pWin->u4LumYSum[idx] = u4Sum[3];
				}
			}
		}

		for (i = 0; i < 128; i++) {
			handle->strAEStat.u4Hist[1][i] = handle->pAEStatis->Hist1.u2HistY[i];
			handle->strAEStat.u4Hist[2][i] = handle->pAEStatis->Hist2.u2HistY[i];
		}
		if (handle->isp->isp_drv->isp8_cfg->reg_hist_ir_en) {
			for (i = 0; i < 256; i++)
				handle->strAEStat.u4IRHist[i] = handle->pAEStatis->HistIR.Rgbir_stats[i];
			pAE_CalIRAvgIRTopIRIdx(handle);
		}

		for (u4WinIdx = 0; u4WinIdx < 2; u4WinIdx++) {
			AE_WIN_CFG *pWin = &handle->strAEStat.strWins[u4WinIdx];
			const u32 *pWghts = handle->u4Wghts[handle->strAEStat.eWinWght];
			u32 u4NumX = pWin->u4NumX, u4NumY = pWin->u4NumY;
			u32 u4Weight = 0;
			u32 u4WghtY = 0, u4AvgY = 0;
			u32 idx = 0;

			for (u4SWHIdx = 0; u4SWHIdx < u4NumY; u4SWHIdx++) {
				for (u4SWWIdx = 0; u4SWWIdx < u4NumX; u4SWWIdx++, idx++) {
					u32 u4Wght = u4WinIdx == 0 ? pWghts[u4SWHIdx * 32 + u4SWWIdx] : 1;
					u32 u4Cnt = pWin->u4BlockCnt[idx];
					u32 u4Half = u4Cnt >> 1;

					u4Weight += u4Wght;
					if (u4Cnt == 0)
						continue;
					pWin->u4SortedLumY[idx] = (pWin->u4LumYSum[idx] + u4Half) / u4Cnt;
					pWin->u4LumY[idx] = pWin->u4SortedLumY[idx];
					u4WghtY += pWin->u4LumY[idx] * u4Wght;
					u4AvgY += pWin->u4LumY[idx];
					pWin->u4R[idx] = (pWin->u4R[idx] + u4Half) / u4Cnt;
					pWin->u4G[idx] = (pWin->u4G[idx] + u4Half) / u4Cnt;
					pWin->u4B[idx] = (pWin->u4B[idx] + u4Half) / u4Cnt;
				}
			}
			if (u4Weight)
				u4WghtY = (u4WghtY + (u4Weight >> 1)) / u4Weight;
			if (u4NumX * u4NumY != 0)
				u4AvgY = (u4AvgY + ((u4NumX * u4NumY) >> 1)) / (u4NumX * u4NumY);
			pWin->u4WghtY = u4WghtY;
			pWin->u4AvgY = u4AvgY;
			qsort(pWin->u4SortedLumY, u4NumX * u4NumY, sizeof(u32), compare);
		}
	}

	handle->u4CurY = handle->strAEStat.strWins[0].u4WghtY;
	handle->u4AvgY = handle->strAEStat.strWins[0].u4AvgY;
	if (bAlgoProfiling)
		pAE_Profiling(&strProf, "pAE_CalLumY");
	return 0;
}

/* Average of the darkest or brightest u4Pcent (x10) blocks of a window. */
u32 pAE_CalSortYByPcent(cam_ae_handle_t *handle, u32 idx, bool bFromHigh, u32 u4Pcent)
{
	u32 u4BlockNum = handle->strAEStat.strWins[idx].u4NumX * handle->strAEStat.strWins[idx].u4NumY;
	u32 u4UnitP = MAX(1000 / u4BlockNum, 1);
	u32 u4Cnt = MAX(u4Pcent / u4UnitP, 1);
	u32 u4Residue = u4Pcent - u4Pcent / u4UnitP * u4UnitP;
	u32 u4AvgY = 0;
	int i;

	if (bFromHigh) {
		for (i = u4BlockNum - 1; i >= 0; i--) {
			if (u4Cnt == 0) {
				u4AvgY += handle->strAEStat.strWins[idx].u4SortedLumY[i] * u4Residue;
				break;
			}
			u4AvgY += handle->strAEStat.strWins[idx].u4SortedLumY[i] * u4UnitP;
			u4Cnt--;
		}
	} else {
		for (i = 0; i < u4BlockNum; i++) {
			if (u4Cnt == 0) {
				u4AvgY += handle->strAEStat.strWins[idx].u4SortedLumY[i] * u4Residue;
				break;
			}
			u4AvgY += handle->strAEStat.strWins[idx].u4SortedLumY[i] * u4UnitP;
			u4Cnt--;
		}
	}
	return (u4AvgY + (u4Pcent >> 1)) / MAX(u4Pcent, 1);
}

/*
 * Average level of the brightest or darkest part of a histogram, up to a share
 * of the pixels or a level, with or without the outermost part of it.
 */
int pAE_CalHistogram(cam_ae_handle_t *handle, AE_HIST_SPEC *pHistSpec)
{
	s32 i4BinIdx;
	u32 *pHist = pHistSpec->pHist;
	u32 u4Unit = pHistSpec->u4OutputBins / pHistSpec->u4InputBins;
	u32 u4Weight = 0, u4WghtY = 0;
	u32 u4SkipWeight = 0, u4SkipWghtY = 0;
	u32 u4TotalCnt = pHistSpec->u4TotalPixelCnt;
	u32 u4Pcent = pHistSpec->u4TotalPcentx10;

	if (u4TotalCnt == 0) {
		for (i4BinIdx = 0; i4BinIdx < pHistSpec->u4InputBins; i4BinIdx++)
			u4TotalCnt += pHist[i4BinIdx];
	}
	pHistSpec->u4MaxPcentx10 = 0;
	pHistSpec->u4MaxPcentY = 0;

	if (pHistSpec->eHistOp == AE_HIST_OP_ACC_PCENT) {
		u32 u4TargetCnt = (u4Pcent * u4TotalCnt + 500) / 1000;
		u32 u4SkipCnt = 0;
		u32 u4AccCnt = 0;
		u32 u4AccSkipCnt = 0;

		if (pHistSpec->bSkip == TRUE)
			u4SkipCnt = (pHistSpec->u4SkipPcentx10 * u4TotalCnt + 500) / 1000;
		if (u4SkipCnt > u4TargetCnt)
			u4SkipCnt = 0;

		/* A bin that ends exactly at u4SkipCnt is not skipped. */
		if (pHistSpec->eStartPoint == AE_TONE_BRIGHT) {
			for (i4BinIdx = pHistSpec->u4InputBins - 1; i4BinIdx >= 0; i4BinIdx--) {
				if (pHist[i4BinIdx] > pHistSpec->u4MaxPcentx10) {
					pHistSpec->u4MaxPcentx10 = pHist[i4BinIdx];
					pHistSpec->u4MaxPcentY = (i4BinIdx + 1) * u4Unit - 1;
				}
				if (u4AccCnt + pHist[i4BinIdx] >= u4TargetCnt) {
					u32 u4CurBinCnt = u4TargetCnt - u4AccCnt;

					u4Weight += u4CurBinCnt;
					u4WghtY += (i4BinIdx + 1) * u4CurBinCnt;
					pHistSpec->u4FinalBin = i4BinIdx * u4Unit;
					break;
				}
				u4Weight += pHist[i4BinIdx];
				u4WghtY += (i4BinIdx + 1) * pHist[i4BinIdx];
				u4AccCnt += pHist[i4BinIdx];

				if (u4AccSkipCnt < u4SkipCnt && u4AccSkipCnt + pHist[i4BinIdx] > u4SkipCnt) {
					u32 u4CurBinCnt = u4SkipCnt - u4AccSkipCnt;

					u4SkipWeight += u4CurBinCnt;
					u4SkipWghtY += (i4BinIdx + 1) * u4CurBinCnt;
					u4AccSkipCnt += u4CurBinCnt;
				} else if (u4AccSkipCnt + pHist[i4BinIdx] < u4SkipCnt) {
					u4SkipWeight += pHist[i4BinIdx];
					u4SkipWghtY += (i4BinIdx + 1) * pHist[i4BinIdx];
					u4AccSkipCnt += pHist[i4BinIdx];
				}
			}
		} else {
			for (i4BinIdx = 0; i4BinIdx < pHistSpec->u4InputBins; i4BinIdx++) {
				if (pHist[i4BinIdx] > pHistSpec->u4MaxPcentx10) {
					pHistSpec->u4MaxPcentx10 = pHist[i4BinIdx];
					pHistSpec->u4MaxPcentY = i4BinIdx * u4Unit;
				}
				if (u4AccCnt + pHist[i4BinIdx] >= u4TargetCnt) {
					u32 u4CurBinCnt = u4TargetCnt - u4AccCnt;

					u4Weight += u4CurBinCnt;
					u4WghtY += i4BinIdx * u4CurBinCnt;
					pHistSpec->u4FinalBin = i4BinIdx * u4Unit;
					break;
				}
				u4Weight += pHist[i4BinIdx];
				u4WghtY += i4BinIdx * pHist[i4BinIdx];
				u4AccCnt += pHist[i4BinIdx];

				if (u4AccSkipCnt < u4SkipCnt && u4AccSkipCnt + pHist[i4BinIdx] > u4SkipCnt) {
					u32 u4CurBinCnt = u4SkipCnt - u4AccSkipCnt;

					u4SkipWeight += u4CurBinCnt;
					u4SkipWghtY += i4BinIdx * u4CurBinCnt;
					u4AccSkipCnt += u4CurBinCnt;
				} else if (u4AccSkipCnt + pHist[i4BinIdx] < u4SkipCnt) {
					u4SkipWeight += pHist[i4BinIdx];
					u4SkipWghtY += i4BinIdx * pHist[i4BinIdx];
					u4AccSkipCnt += pHist[i4BinIdx];
				}
			}
		}
	} else if (pHistSpec->eHistOp == AE_HIST_OP_ACC_THD) {
		u32 uTargetThd = (pHistSpec->u4TotalThd + (u4Unit >> 1)) / u4Unit;
		u32 uSkipThd = (pHistSpec->u4SkipThd + (u4Unit >> 1)) / u4Unit;

		pHistSpec->u4AccPcentx10 = 0;
		if (pHistSpec->eStartPoint == AE_TONE_BRIGHT) {
			if (uTargetThd >= uSkipThd)
				pHistSpec->bSkip = FALSE;
			for (i4BinIdx = pHistSpec->u4InputBins - 1; i4BinIdx > uTargetThd; i4BinIdx--) {
				pHistSpec->u4AccPcentx10 += pHist[i4BinIdx];
				if (pHist[i4BinIdx] > pHistSpec->u4MaxPcentx10) {
					pHistSpec->u4MaxPcentx10 = pHist[i4BinIdx];
					pHistSpec->u4MaxPcentY = (i4BinIdx + 1) * u4Unit - 1;
				}
				u4Weight += pHist[i4BinIdx];
				u4WghtY += (i4BinIdx + 1) * pHist[i4BinIdx];
				if (pHistSpec->bSkip == TRUE && i4BinIdx > uSkipThd) {
					u4SkipWeight += pHist[i4BinIdx];
					u4SkipWghtY += (i4BinIdx + 1) * pHist[i4BinIdx];
				}
			}
		} else {
			if (uTargetThd <= uSkipThd)
				pHistSpec->bSkip = FALSE;
			for (i4BinIdx = 0; i4BinIdx < uTargetThd; i4BinIdx++) {
				pHistSpec->u4AccPcentx10 += pHist[i4BinIdx];
				if (pHist[i4BinIdx] > pHistSpec->u4MaxPcentx10) {
					pHistSpec->u4MaxPcentx10 = pHist[i4BinIdx];
					pHistSpec->u4MaxPcentY = i4BinIdx * u4Unit;
				}
				u4Weight += pHist[i4BinIdx];
				u4WghtY += i4BinIdx * pHist[i4BinIdx];
				if (pHistSpec->bSkip == TRUE && i4BinIdx < uSkipThd) {
					u4SkipWeight += pHist[i4BinIdx];
					u4SkipWghtY += i4BinIdx * pHist[i4BinIdx];
				}
			}
		}
		pHistSpec->u4AccPcentx10 = (pHistSpec->u4AccPcentx10 * 1000 + (u4TotalCnt >> 1)) / u4TotalCnt;
	} else {
		return 0;
	}

	u4WghtY -= u4SkipWghtY;
	u4Weight -= u4SkipWeight;
	pHistSpec->u4AvgY = 47;
	pHistSpec->u4AvgYx4 = 47 * 4;
	if (u4Weight != 0) {
		pHistSpec->u4AvgYx4 = (u4WghtY * u4Unit * 4 + (u4Weight >> 1)) / u4Weight;
		pHistSpec->u4AvgY = (pHistSpec->u4AvgYx4 + 2) >> 2;
	}
	return 0;
}

static u32 pAE_WghtMix(u32 u4Wght, u32 u4A, u32 u4B)
{
	return (u4Wght * u4A + (1024 - u4Wght) * u4B + 512) >> 10;
}

static inline void pAE_InitHistSpec(cam_ae_handle_t *handle, AE_HIST_SPEC *pHistSpec, AE_TONE eStartPoint)
{
	pHistSpec->pHist = handle->strAEStat.u4Hist[1];
	pHistSpec->u4InputBins = 128;
	pHistSpec->u4OutputBins = 256;
	pHistSpec->eHistOp = AE_HIST_OP_ACC_PCENT;
	pHistSpec->eStartPoint = eStartPoint;
	pHistSpec->bSkip = FALSE;
}

int pAE_GetSceneDynamicRange(cam_ae_handle_t *handle)
{
	u32 u4BrightWghtY, u4DarkWghtY;
	AE_HIST_SPEC strHistSpec = { 0 };

	pAE_InitHistSpec(handle, &strHistSpec, AE_TONE_BRIGHT);
	handle->strSceneDR.u4StsBrightPcent = UNInterp(handle->strSceneDR.strBrightPcentByLUT, handle->i4CurBV);
	strHistSpec.u4TotalPcentx10 = handle->strSceneDR.u4StsBrightPcent;
	pAE_CalHistogram(handle, &strHistSpec);
	handle->strSceneDR.u4StsBTY = strHistSpec.u4AvgY;
	handle->strSceneDR.u4StsBTBlockY = pAE_CalSortYByPcent(handle, 0, TRUE, handle->strSceneDR.u4StsBrightPcent);
	u4BrightWghtY = pAE_WghtMix(handle->strSceneDR.u4BTSortBlockYWeighting,
				    handle->strSceneDR.u4StsBTBlockY, handle->strSceneDR.u4StsBTY);

	pAE_InitHistSpec(handle, &strHistSpec, AE_TONE_DARK);
	handle->strSceneDR.u4StsDarkPcent = UNInterp(handle->strSceneDR.strDarkPcentByLUT, handle->i4CurBV);
	strHistSpec.u4TotalPcentx10 = handle->strSceneDR.u4StsDarkPcent;
	pAE_CalHistogram(handle, &strHistSpec);
	handle->strSceneDR.u4StsDTY = strHistSpec.u4AvgY;
	handle->strSceneDR.u4StsDTBlockY = pAE_CalSortYByPcent(handle, 0, FALSE, handle->strSceneDR.u4StsDarkPcent);
	u4DarkWghtY = pAE_WghtMix(handle->strSceneDR.u4DTSortBlockYWeighting,
				  handle->strSceneDR.u4StsDTBlockY, handle->strSceneDR.u4StsDTY);
	u4DarkWghtY = MAX(u4DarkWghtY, 1);

	handle->strSceneDR.u4DR = (u4BrightWghtY << 14) / u4DarkWghtY;
	return 0;
}

/* The levels of a tone table moved towards i4Goal, by u4Ratio / 1024. */
static inline void pAE_MixLut(INTP_LUT *pLut, u32 u4Num, s32 i4Goal, u32 u4Ratio)
{
	int i;

	for (i = 0; i < u4Num; i++)
		pLut->i4Y[i] = UInterp(0, 1024, pLut->i4Y[i], i4Goal, u4Ratio);
}

static inline void pAE_SetHistSpec(cam_ae_handle_t *handle, AE_HIST_SPEC *pHistSpec, const AE_HIST_METERING *pMeter)
{
	pHistSpec->pHist = handle->strAEStat.u4Hist[1];
	pHistSpec->u4InputBins = 128;
	pHistSpec->u4OutputBins = 256;
	pHistSpec->eHistOp = pMeter->eHistOp;
	pHistSpec->eStartPoint = pMeter->eStartPoint;
	pHistSpec->bSkip = pMeter->bSkip;
}

static inline u32 pAE_GetStrategyBTDT(cam_ae_handle_t *handle)
{
	u32 u4ToneBalanceTarget;
	AE_HIST_SPEC strHistSpec = { 0 };
	s32 i4OffsetUpper, i4OffsetLower;
	u32 u4Max, u4Min;

	if (handle->strStrategyParam.eStrategy == AE_STGY_BRIGHTTONE) {
		AE_HIST_METERING *pTone = &handle->strStrategyBTDT.strBrightTone;

		pAE_SetHistSpec(handle, &strHistSpec, pTone);
		pTone->u4StsPcent = UNInterp(pTone->strTotalPcentByLUT, handle->i4CurBV);
		pTone->u4StsPcent = UInterp(0, 1024, pTone->u4StsPcent, 10, handle->strStrategyBTDT.u4BTSensitivity);
		pTone->u4StsTarget = UNInterp(pTone->strTargetByLUT, handle->strSceneDR.u4DR);
		pTone->u4StsTarget = UInterp(0, 1024, pTone->u4StsTarget, handle->u4Target,
					     handle->strStrategyBTDT.u4BTStrength);
		strHistSpec.u4TotalPcentx10 = pTone->u4StsPcent;
		pAE_CalHistogram(handle, &strHistSpec);
		pTone->u4CurY = strHistSpec.u4AvgY;
		handle->strStrategyBTDT.u4BTFinalTarget =
			(handle->u4CurY * pTone->u4StsTarget + (strHistSpec.u4AvgY >> 1)) / MAX(strHistSpec.u4AvgY, 1);

		if (handle->strStrategyBTDT.u4BTFinalTarget < handle->u4Target)
			handle->strStrategyBTDT.u4StsFinalTarget =
				(handle->strStrategyParam.u4Weighting * handle->strStrategyBTDT.u4BTFinalTarget +
				 (1024 - handle->strStrategyParam.u4Weighting) * handle->u4Target) >> 10;
		else
			handle->strStrategyBTDT.u4StsFinalTarget = handle->u4Target;
	} else if (handle->strStrategyParam.eStrategy == AE_STGY_DARKTONE) {
		AE_HIST_METERING *pTone = &handle->strStrategyBTDT.strDarkTone;

		pAE_SetHistSpec(handle, &strHistSpec, pTone);
		pTone->u4StsPcent = UNInterp(pTone->strTotalPcentByLUT, handle->i4CurBV);
		pTone->u4StsPcent = UInterp(0, 1024, pTone->u4StsPcent, 10, handle->strStrategyBTDT.u4DTSensitivity);
		pTone->u4StsTarget = UNInterp(pTone->strTargetByLUT, handle->i4CurBV);
		pTone->u4StsTarget = UInterp(0, 1024, pTone->u4StsTarget, handle->u4Target,
					     handle->strStrategyBTDT.u4DTStrength);
		strHistSpec.u4TotalPcentx10 = pTone->u4StsPcent;
		pAE_CalHistogram(handle, &strHistSpec);
		pTone->u4CurY = strHistSpec.u4AvgYx4;
		handle->strStrategyBTDT.u4DTFinalTarget =
			(handle->u4CurY * pTone->u4StsTarget * 4 + (strHistSpec.u4AvgYx4 >> 1)) / MAX(strHistSpec.u4AvgYx4, 1);

		if (handle->strStrategyBTDT.u4DTFinalTarget > handle->u4Target)
			handle->strStrategyBTDT.u4StsFinalTarget =
				(handle->strStrategyParam.u4Weighting * handle->strStrategyBTDT.u4DTFinalTarget +
				 (1024 - handle->strStrategyParam.u4Weighting) * handle->u4Target) >> 10;
		else
			handle->strStrategyBTDT.u4StsFinalTarget = handle->u4Target;
	}

	i4OffsetUpper = UNInterp(handle->strStrategyParam.strUpperBound, handle->i4CurBV);
	i4OffsetLower = UNInterp(handle->strStrategyParam.strLowerBound, handle->i4CurBV);
	u4Max = MIN((s32)(handle->u4Target + i4OffsetUpper), 255);
	u4Min = MAX((s32)(handle->u4Target - i4OffsetLower), 10);
	handle->u4UpperTarget = u4Max;
	handle->u4LowerTarget = u4Min;
	u4ToneBalanceTarget = CLAMP(handle->strStrategyBTDT.u4StsFinalTarget, u4Min, u4Max);
	handle->strStrategyBTDT.u4StsFinalTarget = u4ToneBalanceTarget;
	return u4ToneBalanceTarget;
}

/*
 * Target of the automatic strategy: the bright, middle and dark tones each ask
 * for a target, which strToneBalance.u4StsFinalTarget combines.
 */
static u32 pAE_GetToneBalanceTarget(cam_ae_handle_t *handle)
{
	AE_TONEBALANCE_TARGET *pTB = &handle->strToneBalance;
	AE_HIST_SPEC strHistSpec = { 0 };
	u32 u4MinBVTarget = handle->u4Target;
	u32 u4Strength = pTB->u4Strength;
	u32 u4Sensitivity = pTB->u4Sensitivity;
	u32 u4MinBTPcent = 10;
	u32 u4MaxMTPcent = 900, u4MinMTTarget = 4;
	u32 u4MaxDTPcent = 900, u4MinDTTarget = 4;
	s32 s4ForceStr = property_get_int("ae.debug.force_auto_str", -1);
	s32 s4ForceSnty = property_get_int("ae.debug.force_auto_snty", -1);
	INTP_LUT strLut;
	u32 u4ModifyMaxBTTarget, u4Ratio, u4BTTarget;
	u32 u4BrightWghtY, u4DarkWghtY;
	u32 u4Upper, u4ToneBalanceTarget;
	s32 i4OffsetUpper, i4OffsetLower;
	u32 u4Max, u4Min;

	if (s4ForceStr >= 0) {
		u4Strength = CLAMP(s4ForceStr, 0, 1024);
		AE_DBG(DBG_HIST, "[%s] ForceStrength: %d\n", __FUNCTION__, u4Strength);
	}
	if (s4ForceSnty >= 0) {
		u4Sensitivity = CLAMP(s4ForceSnty, 0, 1024);
		AE_DBG(DBG_HIST, "[%s] ForceSensitivity: %d\n", __FUNCTION__, u4Sensitivity);
	}

	/* Bright tone. The share table is changed by the size of the target table. */
	pAE_SetHistSpec(handle, &strHistSpec, &pTB->strBrightTone);
	strLut = pTB->strBrightTone.strTotalPcentByLUT;
	pAE_MixLut(&strLut, pTB->strBrightTone.strTargetByLUT.u2NumOfPoints, u4MinBTPcent, u4Sensitivity);
	pTB->strBrightTone.u4StsPcent = UNInterp(strLut, handle->i4CurBV);
	strHistSpec.u4TotalPcentx10 = pTB->strBrightTone.u4StsPcent;
	pAE_CalHistogram(handle, &strHistSpec);

	pTB->u4StsBTBVProb = UNInterp(pTB->strBTTargetByBV, handle->i4CurBV);
	u4ModifyMaxBTTarget = pTB->strBrightTone.strTargetByLUT.i4Y[pTB->strBrightTone.strTargetByLUT.u2NumOfPoints - 1];
	u4Ratio = (UInterp(0, 1024, u4ModifyMaxBTTarget, pTB->strBrightTone.strTargetByLUT.i4Y[0], pTB->u4StsBTBVProb) << 10);
	u4Ratio /= MAX((s32)u4ModifyMaxBTTarget, 1);
	u4BTTarget = UNInterp(pTB->strBrightTone.strTargetByLUT, handle->strSceneDR.u4DR);
	u4BTTarget = (u4BTTarget * MIN(u4Ratio, 1024) + 512) >> 10;
	u4BTTarget = MAX(u4BTTarget, u4MinBVTarget);
	pTB->u4StsBTDRTarget = UInterp(0, 1024, u4BTTarget, u4MinBVTarget, u4Strength);
	pTB->strBrightTone.u4StsTarget = pTB->u4StsBTDRTarget;

	pTB->u4StsBTBlockY = pAE_CalSortYByPcent(handle, 0, TRUE, pTB->strBrightTone.u4StsPcent);
	pTB->u4BTBlockYWeighting = UNInterp(pTB->strBTBYWghtLUT, handle->i4CurBV);
	u4BrightWghtY = pAE_WghtMix(pTB->u4BTBlockYWeighting, pTB->u4StsBTBlockY, strHistSpec.u4AvgY);
	u4BrightWghtY = MAX(u4BrightWghtY, 1);
	pTB->u4StsBTWghtY = u4BrightWghtY;
	pTB->strBrightTone.u4CurY = strHistSpec.u4AvgY;
	pTB->u4StsBTTarget = (handle->u4CurY * pTB->strBrightTone.u4StsTarget + (u4BrightWghtY >> 1)) / u4BrightWghtY;

	/* Middle tone: the same share is left out at both ends. */
	pAE_SetHistSpec(handle, &strHistSpec, &pTB->strMidTone);
	strHistSpec.bSkip = TRUE;
	strLut = pTB->strMidTone.strTotalPcentByLUT;
	pAE_MixLut(&strLut, strLut.u2NumOfPoints, u4MaxMTPcent, u4Sensitivity);
	pTB->strMidTone.u4StsPcent = UNInterp(strLut, handle->i4CurBV);
	strHistSpec.u4TotalPcentx10 = pTB->strMidTone.u4StsPcent;
	strHistSpec.u4SkipPcentx10 = (1000 - strHistSpec.u4TotalPcentx10) >> 1;
	strLut = pTB->strMidTone.strTargetByLUT;
	pAE_MixLut(&strLut, strLut.u2NumOfPoints, u4MinMTTarget, u4Strength);
	pTB->strMidTone.u4StsTarget = UNInterp(strLut, handle->i4CurBV);
	pAE_CalHistogram(handle, &strHistSpec);
	strHistSpec.u4AvgY = MAX(strHistSpec.u4AvgY, 1);
	pTB->strMidTone.u4CurY = strHistSpec.u4AvgY;
	pTB->strMidTone.u4SkipPcentx10 = strHistSpec.u4SkipPcentx10;
	pTB->u4StsMTTarget = (handle->u4CurY * pTB->strMidTone.u4StsTarget + (strHistSpec.u4AvgY >> 1)) / strHistSpec.u4AvgY;

	/* Dark tone, smoothed over frames unless there is only one. */
	pAE_SetHistSpec(handle, &strHistSpec, &pTB->strDarkTone);
	strLut = pTB->strDarkTone.strTotalPcentByLUT;
	pAE_MixLut(&strLut, strLut.u2NumOfPoints, u4MaxDTPcent, u4Sensitivity);
	pTB->strDarkTone.u4StsPcent = UNInterp(strLut, handle->i4CurBV);
	strHistSpec.u4TotalPcentx10 = pTB->strDarkTone.u4StsPcent;
	strLut = pTB->strDarkTone.strTargetByLUT;
	pAE_MixLut(&strLut, strLut.u2NumOfPoints, u4MinDTTarget, u4Strength);
	pTB->strDarkTone.u4StsTarget = UNInterp(strLut, handle->i4CurBV);
	pAE_CalHistogram(handle, &strHistSpec);
	pTB->u4StsDTBlockY = pAE_CalSortYByPcent(handle, 0, FALSE, pTB->strDarkTone.u4StsPcent);
	u4DarkWghtY = pAE_WghtMix(pTB->u4DTBlockYWeighting, pTB->u4StsDTBlockY * 4, strHistSpec.u4AvgYx4);
	u4DarkWghtY = MAX(u4DarkWghtY, 1);
	pTB->u4StsDTDarkWghtY = u4DarkWghtY;
	pTB->strDarkTone.u4CurY = strHistSpec.u4AvgY;
	pTB->u4StsNotSmoothedDTTarget =
		(handle->u4CurY * pTB->strDarkTone.u4StsTarget * 4 + (u4DarkWghtY >> 1)) / u4DarkWghtY;
	pTB->u4StsNotSmoothedDTTarget = MIN(pTB->u4StsNotSmoothedDTTarget, 255);
	if (handle->bOneShot)
		pTB->u4StsDTTarget = pTB->u4StsNotSmoothedDTTarget;
	else
		pTB->u4StsDTTarget = (pTB->u4StsDTTarget * 3 + pTB->u4StsNotSmoothedDTTarget + 2) >> 2;

	/* Limit for the middle and dark tones. */
	pTB->strMidDarkToneLimit.u4StsPcent = UNInterp(pTB->strMidDarkToneLimit.strTotalPcentByLUT, handle->i4CurBV);
	pTB->strMidDarkToneLimit.u4StsTarget = UNInterp(pTB->strMidDarkToneLimit.strTargetByLUT, handle->i4CurBV);
	pAE_SetHistSpec(handle, &strHistSpec, &pTB->strMidDarkToneLimit);
	strHistSpec.u4TotalPcentx10 = pTB->strMidDarkToneLimit.u4StsPcent;
	pAE_CalHistogram(handle, &strHistSpec);
	pTB->strMidDarkToneLimit.u4CurY = strHistSpec.u4AvgY;
	if (strHistSpec.u4AvgY == 0)
		u4Upper = handle->u4Target;
	else
		u4Upper = (handle->u4CurY * pTB->strMidDarkToneLimit.u4StsTarget + (strHistSpec.u4AvgY >> 1)) /
			  strHistSpec.u4AvgY;
	u4Upper = CLAMP(u4Upper, 10, 200);
	pTB->u4StsMTDTTargetUpper = u4Upper;

	u4ToneBalanceTarget = MAX(pTB->u4StsDTTarget, pTB->u4StsMTTarget);
	u4ToneBalanceTarget = MAX(u4ToneBalanceTarget, pTB->strDarkTone.u4StsTarget);
	u4ToneBalanceTarget = MIN(u4ToneBalanceTarget, u4Upper);
	u4ToneBalanceTarget = MAX(u4ToneBalanceTarget, pTB->u4StsBTTarget);

	i4OffsetUpper = UNInterp(handle->strStrategyParam.strUpperBound, handle->i4CurBV);
	i4OffsetLower = UNInterp(handle->strStrategyParam.strLowerBound, handle->i4CurBV);
	u4Max = MIN((s32)(handle->u4Target + i4OffsetUpper), 255);
	u4Min = MAX((s32)(handle->u4Target - i4OffsetLower), 10);
	handle->u4UpperTarget = u4Max;
	handle->u4LowerTarget = u4Min;
	pTB->u4StsFinalTarget = CLAMP(u4ToneBalanceTarget, u4Min, u4Max);
	AE_DBG(DBG_SENSOR, "[%s] Offset Upper/Lower:%d/%d, Max/Min:%d/%d \n", __FUNCTION__,
	       (int)i4OffsetUpper, (int)i4OffsetLower, u4Max, u4Min);
	return 0;
}

static int pAE_GetSceneTarget(cam_ae_handle_t *handle)
{
	static PROF_t strProf;
	u32 u4ToneTarget = handle->u4Target;
	u32 u4BLTarget = handle->u4Target;
	u32 u4COETarget = handle->u4Target;
	u32 u4SceneTarget;
	bool bAlgoProfiling;

	handle->uDbgLevel = property_get_int("ae.debug.level", 0);
	bAlgoProfiling = (handle->uDbgLevel & DBG_PROFILING) != 0;
	if (bAlgoProfiling)
		pAE_Profiling(&strProf, "pAE_GetSceneTarget");

	if (handle->uDbgLevel) {
		if (property_get_int("ae.debug.bl.enable", -1) > 0)
			handle->strFgBgBalance.bBackLightEnable = property_get_int("ae.debug.bl.enable", -1);
		if (property_get_int("ae.debug.coe.enable", -1) > 0)
			handle->strFgBgBalance.bCenterOverExpoEnable = property_get_int("ae.debug.coe.enable", -1);
	}

	pAE_GetSceneDynamicRange(handle);
	if (handle->strStrategyParam.eStrategy == AE_STGY_AUTO) {
		if (handle->strToneBalance.bEnable == TRUE) {
			pAE_GetToneBalanceTarget(handle);
			u4ToneTarget = handle->strToneBalance.u4StsFinalTarget;
		}
	} else {
		u4ToneTarget = pAE_GetStrategyBTDT(handle);
	}
	if (bAlgoProfiling)
		pAE_Profiling(&strProf, "Tone Balance");

	/* The backlight and centre targets are not worked out: they stay at the default. */
	if (handle->strFgBgBalance.bBackLightEnable == TRUE || handle->strFgBgBalance.bCenterOverExpoEnable == TRUE)
		u4SceneTarget = u4BLTarget;
	else
		u4SceneTarget = u4ToneTarget;
	if (bAlgoProfiling)
		pAE_Profiling(&strProf, "FgBg Balance");

	AE_DBG(DBG_HIST, "==s=================================================================================\n");
	if (handle->strStrategyParam.eStrategy == AE_STGY_AUTO)
		AE_DBG(DBG_HIST, "[%s] AEMode:%d, Scene:%d, Stgy:%d, AvgY/CurY/SceneTarget/Lnty, %d,%d,%d,%d\n"
		       " BV(LVx10):%d(%d), DR:%d(%g) %d(P:%d)(BlkY:%d),%d(P:%d)(BlkY:%d)\n"
		       " HistType:%d, Final(Tone/BL/COE):%d,%d,%d,Prob[BL/COE]:%d,%d, En[BL/COE]:%d,%d\n"
		       " Strength:%d, Sensitivity:%d\n"
		       " BT, P:%d, BVProb:%d, [BlkWght:%d,BlkY:%d,HistY:%d, WghtY:%d],Tg:%d, Final:%d\n"
		       " MT, HistY:%d,Tg:%d,Final:%d \n"
		       " DT, P:%d,[Wght:%d/BlkY:%d/HistY:%d/WghtY:%d],Tg:%d,Final:%d\n"
		       " BL EVProb:%d/BVProb:%d/FinalProb:%d,COEProb:%d, BL/COE Tgt:%d,%d \n"
		       " BL Idx/Diff/Fg/Bg, %d, %d, %d,%d, COE FgY/HistY/BgY, %d, %d, %d, Ratio/Prob, %d,%d\n"
		       " u4BLTarget:%d, u4COETarget:%d, u4ToneTarget:%d, MTDTUpper/Upper/Lower:%d/%d/%d\n",
		       __FUNCTION__, handle->eExpMode, handle->eScene, handle->strStrategyParam.eStrategy,
		       handle->u4AvgY, handle->u4CurY, u4SceneTarget, handle->u4LinearityDeltaEV,
		       (int)handle->i4CurBV, handle->u4CurLVx10, handle->strSceneDR.u4DR,
		       handle->strSceneDR.u4DR * 1000.0 / 16384, handle->strSceneDR.u4StsBTY,
		       handle->strSceneDR.u4StsBrightPcent, handle->strSceneDR.u4StsBTBlockY,
		       handle->strSceneDR.u4StsDTY, handle->strSceneDR.u4StsDarkPcent,
		       handle->strSceneDR.u4StsDTBlockY, handle->eHistType, handle->strToneBalance.u4StsFinalTarget,
		       handle->strFgBgBalance.u4StsBLTarget, handle->strFgBgBalance.u4StsCOETarget,
		       handle->strFgBgBalance.u4StsBackLightFinalProb, handle->strFgBgBalance.u4StsCOEProb,
		       handle->strFgBgBalance.bBackLightEnable, handle->strFgBgBalance.bCenterOverExpoEnable,
		       handle->strToneBalance.u4Strength, handle->strToneBalance.u4Sensitivity,
		       handle->strToneBalance.strBrightTone.u4StsPcent, handle->strToneBalance.u4StsBTBVProb,
		       handle->strToneBalance.u4BTBlockYWeighting, handle->strToneBalance.u4StsBTBlockY,
		       handle->strToneBalance.strBrightTone.u4CurY, handle->strToneBalance.u4StsBTWghtY,
		       handle->strToneBalance.strBrightTone.u4StsTarget, handle->strToneBalance.u4StsBTTarget,
		       handle->strToneBalance.strMidTone.u4CurY, handle->strToneBalance.strMidTone.u4StsTarget,
		       handle->strToneBalance.u4StsMTTarget, handle->strToneBalance.strDarkTone.u4StsPcent,
		       handle->strToneBalance.u4DTBlockYWeighting, handle->strToneBalance.u4StsDTBlockY,
		       handle->strToneBalance.strDarkTone.u4CurY, (handle->strToneBalance.u4StsDTDarkWghtY + 2) >> 2,
		       handle->strToneBalance.strDarkTone.u4StsTarget, handle->strToneBalance.u4StsDTTarget,
		       handle->strFgBgBalance.u4StsBackLightEVDProb, handle->strFgBgBalance.u4StsBackLightBVProb,
		       handle->strFgBgBalance.u4StsBackLightFinalProb, handle->strFgBgBalance.u4StsCOEProb,
		       handle->strFgBgBalance.u4StsBLTarget, handle->strFgBgBalance.u4StsCOETarget,
		       handle->strFgBgBalance.u4StsMaxBLIdx,
		       handle->strFgBgBalance.strBL[handle->strFgBgBalance.u4StsMaxBLIdx].u4FgBgRatio,
		       handle->strFgBgBalance.strBL[handle->strFgBgBalance.u4StsMaxBLIdx].u4FgY,
		       handle->strFgBgBalance.strBL[handle->strFgBgBalance.u4StsMaxBLIdx].u4BgY,
		       handle->strFgBgBalance.u4StsCOEBlockY, handle->strFgBgBalance.u4StsCOEHistY,
		       handle->strFgBgBalance.strCOE.u4BgY, handle->strFgBgBalance.strCOE.u4FgBgRatio,
		       handle->strFgBgBalance.u4StsCOEProb, u4BLTarget, u4COETarget, u4ToneTarget,
		       handle->strToneBalance.u4StsMTDTTargetUpper, handle->u4UpperTarget, handle->u4LowerTarget);
	else
		AE_DBG(DBG_HIST, "[%s] AEMode:%d, Scene:%d, Stgy:%d, AvgY/CurY/SceneTarget/Lnty, %d,%d,%d,%d\n"
		       " BV(LV):%d(%d), DR:%d(%g) %d(P:%d)(BlkY:%d),%d(P:%d)(BlkY:%d)\n"
		       "BT Strength:%d, Sensitivity:%d, DT Strength:%d, Sensitivity:%d\n"
		       "BT Pcent:%d, CurY:%d, Target:%d, Final:%d\n"
		       "DT Pcent:%d, CurY:%d, Target:%d, Final:%d\n"
		       "Wght:%d, Upper/Lower:%d/%d, Final:%d\n",
		       __FUNCTION__, handle->eExpMode, handle->eScene, handle->strStrategyParam.eStrategy,
		       handle->u4AvgY, handle->u4CurY, u4SceneTarget, handle->u4LinearityDeltaEV,
		       (int)handle->i4CurBV, handle->u4CurLVx10, handle->strSceneDR.u4DR,
		       handle->strSceneDR.u4DR * 1000.0 / 16384, handle->strSceneDR.u4StsBTY,
		       handle->strSceneDR.u4StsBrightPcent, handle->strSceneDR.u4StsBTBlockY,
		       handle->strSceneDR.u4StsDTY, handle->strSceneDR.u4StsDarkPcent,
		       handle->strSceneDR.u4StsDTBlockY, handle->strStrategyBTDT.u4BTStrength,
		       handle->strStrategyBTDT.u4BTSensitivity, handle->strStrategyBTDT.u4DTStrength,
		       handle->strStrategyBTDT.u4DTSensitivity, handle->strStrategyBTDT.strBrightTone.u4StsPcent,
		       handle->strStrategyBTDT.strBrightTone.u4CurY,
		       handle->strStrategyBTDT.strBrightTone.u4StsTarget, handle->strStrategyBTDT.u4BTFinalTarget,
		       handle->strStrategyBTDT.strDarkTone.u4StsPcent, handle->strStrategyBTDT.strDarkTone.u4CurY,
		       handle->strStrategyBTDT.strDarkTone.u4StsTarget, handle->strStrategyBTDT.u4DTFinalTarget,
		       handle->strStrategyParam.u4Weighting, handle->u4UpperTarget, handle->u4LowerTarget,
		       handle->strStrategyBTDT.u4StsFinalTarget);
	AE_DBG(DBG_HIST, "==e=================================================================================\n");
	return u4SceneTarget;
}

static int pAE_ProcessCMD(cam_ae_handle_t *handle)
{
	if (handle->user_setting_changed == TRUE) {
		handle->i4EVComp = handle->user_setting.i4EVComp;
		handle->u4EVCompGrad = handle->user_setting.u4EVCompGrad;
		handle->strConvRatio = handle->user_setting.strConvRatio;
		handle->u2ConvIntoStableThd = handle->user_setting.u2ConvIntoStableThd;
		handle->u2ConvOutStableThd = handle->user_setting.u2ConvOutStableThd;
		handle->eFlicker = handle->user_setting.eFlicker;
		handle->eFlickerMode = handle->user_setting.eFlickerMode;
		handle->strManualExp = handle->user_setting.strApexExpo;
		handle->strStrategyParam = handle->user_setting.strStrategyParam;
		handle->strAEStat.eWinWght = handle->user_setting.eWinWght;
		if (handle->user_setting.eChangeWinWght < AE_WGT_END)
			memcpy(handle->u4Wghts[handle->user_setting.eChangeWinWght],
			       handle->user_setting.u4Wghts, sizeof(handle->user_setting.u4Wghts));
		handle->eSceneMode = handle->user_setting.eSceneMode;
		handle->eScene = handle->user_setting.eScene;
		handle->strIrLED = handle->user_setting.strIrLED;
		handle->bForceReCal = TRUE;
		handle->user_setting_changed = FALSE;
	}
	return 0;
}

static int pAE_GetPlainExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *strPlainExpoTbl)
{
	if (strPlainExpoTbl)
		*strPlainExpoTbl = handle->user_setting.strPlainExpoTbl;
	return 0;
}

static int pAE_SetPlainExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *strPlainExpoTbl)
{
	u32 u4MaxISPGain = 0, u4MinISPGain = 0x40000;
	u32 u4MaxSensorGain = 0, u4MinSensorGain = 0x40000;
	u32 u4MaxUSec = 0, u4MinUSec = 1000000;
	u32 u4MaxAperture = 220, u4MinAperture = 10;
	bool bValidTbl;
	int i;

	if (!strPlainExpoTbl || strPlainExpoTbl->u4NumPoints == 0 ||
	    strPlainExpoTbl->u4NumPoints > EXPO_POINT_NUM) {
		AE_ERR("--------------- NULL pointer OR EmptyExpoTbl:%d !!\n",
		       strPlainExpoTbl ? strPlainExpoTbl->u4NumPoints : 0);
		return 0;
	}

	for (i = 0; i < strPlainExpoTbl->u4NumPoints; i++) {
		AE_EXPO_POINT *pPoint = &strPlainExpoTbl->ExpoTbl[i];
		u32 u4TmpISPGain;

		if (pPoint->u4SensorGain == 0) {
			AE_ERR("--------------- strPlainExpoTbl->ExpoTbl[%d].u4SensorGain = 0!!\n", i);
			return 0;
		}
		u4TmpISPGain = pPoint->u4TotalGain * GAIN_1X / pPoint->u4SensorGain;
		u4MaxUSec = MAX(u4MaxUSec, pPoint->u4USec);
		u4MaxISPGain = MAX(u4MaxISPGain, u4TmpISPGain);
		u4MinISPGain = MIN(u4MinISPGain, u4TmpISPGain);
		u4MinUSec = MIN(u4MinUSec, pPoint->u4USec);
		/* The largest aperture has the smallest F number. */
		u4MaxAperture = MIN(u4MaxAperture, pPoint->u4FNumx10);
		u4MinAperture = MAX(u4MinAperture, pPoint->u4FNumx10);
		if (u4MaxISPGain > handle->strExpoVal.u4HWISPMaxGain) {
			AE_ERR("u4MaxISPGain > 16x\n");
			u4MaxISPGain = handle->strExpoVal.u4HWISPMaxGain;
		}
		u4MaxSensorGain = MAX(u4MaxSensorGain, pPoint->u4SensorGain);
		u4MinSensorGain = MIN(u4MinSensorGain, pPoint->u4SensorGain);
		AE_DBG(DBG_API, "[%s]--idx:%d----F#/US/TGain/AGain:%d/%d/%d/%d\n", __FUNCTION__, i,
		       pPoint->u4FNumx10, pPoint->u4USec, pPoint->u4TotalGain, pPoint->u4SensorGain);
	}
	strPlainExpoTbl->u4MinISPGain = u4MinISPGain;
	strPlainExpoTbl->u4MinSensorGain = u4MinSensorGain;
	strPlainExpoTbl->u4MinUSec = u4MinUSec;
	strPlainExpoTbl->u4MaxISPGain = u4MaxISPGain;
	strPlainExpoTbl->u4MaxSensorGain = u4MaxSensorGain;
	strPlainExpoTbl->u4MaxUSec = u4MaxUSec;

	bValidTbl = u4MinSensorGain >= handle->strExpoVal.u4HWSensorMinGain &&
		    u4MaxSensorGain <= handle->strExpoVal.u4HWSensorMaxGain &&
		    u4MaxUSec <= handle->strExpoVal.u4HWSensorMaxUS;
	if (!bValidTbl) {
		__android_log_print(ANDROID_LOG_ERROR, "AE",
			"[%s]-------------HW:%d/%d/%d/%d-----TBL:%d/%d/%d/%d-----Plain Table is not valid!\n", __FUNCTION__,
			handle->strExpoVal.u4HWSensorMinGain, handle->strExpoVal.u4HWSensorMaxGain,
			handle->strExpoVal.u4HWSensorMinUS, handle->strExpoVal.u4HWSensorMaxUS,
			u4MinSensorGain, u4MaxSensorGain, u4MinUSec, u4MaxUSec);
		return 0;
	}

	pthread_mutex_lock(&handle->CmdMutex);
	handle->strExpoVal.u4MinISPGain = u4MinISPGain;
	handle->strExpoVal.u4MaxISPGain = u4MaxISPGain;
	handle->strExpoVal.u4MinSensorGain = u4MinSensorGain;
	handle->strExpoVal.u4MaxSensorGain = u4MaxSensorGain;
	handle->strExpoVal.u4MinShutter = u4MinUSec;
	handle->strExpoVal.u4MaxShutter = u4MaxUSec;
	handle->strExpoVal.u4HWMinAperture = u4MinAperture;
	handle->strExpoVal.u4HWMaxAperture = u4MaxAperture;
	AE_DBG(DBG_API, "[%s]----Min/Max F#: %d,%d, Min/Max Shutter: %d,%d, Min/Max AGain: %d,%d, Min/Max DGain: %d,%d \n",
	       __FUNCTION__, u4MinAperture, u4MaxAperture, u4MinUSec, u4MaxUSec,
	       u4MinSensorGain, u4MaxSensorGain, u4MinISPGain, u4MaxISPGain);

	handle->strPlainExpoTbl = *strPlainExpoTbl;
	handle->user_setting.strPlainExpoTbl = *strPlainExpoTbl;
	if (handle->eFPSCtrl == eFPS_FIX) {
		if (handle->u4CurFPS != 0)
			pAE_DoPlainTblConvByFPS(strPlainExpoTbl, handle->u4CurFPS);
		handle->strExpoVal.u4MinShutter = strPlainExpoTbl->u4MinUSec;
		handle->strExpoVal.u4MaxShutter = strPlainExpoTbl->u4MaxUSec;
	}
	if (handle->eFPSCtrl == eFPS_FLOAT_WO_STEP)
		pAE_AddLongShutterPoint(handle, u4MaxUSec);
	pAE_ConvExpoTbl(&handle->strCurExpoTbl, strPlainExpoTbl);
	handle->bForceReCal = TRUE;
	pthread_mutex_unlock(&handle->CmdMutex);
	return 1;
}

static s32 pAE_DoDeBanding(cam_ae_handle_t *handle, AE_APEX_EXPO *pExpo)
{
	float fUSec = TV2US(pExpo->i4TVxBASE);
	float fTotalGain = SV2GAIN(pExpo->i4SSVxBASE + pExpo->i4DSVxBASE);
	float fAGain = SV2GAIN(pExpo->i4SSVxBASE);
	float fDGain = fTotalGain * 1024 / fAGain;
	u32 u4InShutterUS = fUSec;
	u32 u4OutShutterUS = u4InShutterUS;
	u32 u4BSUnit = handle->eFlicker == BANDING_60HZ ? 8333 : 10000;
	u32 u4Gain;

	AE_DBG(DBG_SENSOR, "[%s]fInputSensorShutter/Gain/ISP Gain = %f/%f/%f \n", __FUNCTION__, fUSec, fAGain, fDGain);
	if (handle->eFlickerMode == AE_FLICKER_DISABLE)
		return 0;

	if (u4InShutterUS < u4BSUnit) {
		u4Gain = GAIN_1X;
	} else {
		u4OutShutterUS = MAX(u4BSUnit * (u4InShutterUS / u4BSUnit), 1);
		u4Gain = (u4InShutterUS << 10) / u4OutShutterUS;
	}
	handle->u4BandingGain = u4Gain;
	if (handle->bUseDgain2CompBanding)
		fDGain = u4Gain * fDGain / 1024;
	else
		fAGain = u4Gain * fAGain / 1024;

	if (fAGain * fDGain > (float)handle->strExpoVal.u4HWSensorMaxGain * handle->strExpoVal.u4HWISPMaxGain) {
		AE_DBG(DBG_LIMIT, "[%s] Banding limited to %d/%d (AGain/DGain)\n", __FUNCTION__,
		       handle->strExpoVal.u4HWSensorMaxGain, handle->strExpoVal.u4HWISPMaxGain);
		fAGain = handle->strExpoVal.u4HWSensorMaxGain;
		fDGain = handle->strExpoVal.u4HWISPMaxGain;
	} else {
		if (fAGain > handle->strExpoVal.u4HWSensorMaxGain) {
			fDGain = fAGain * fDGain / handle->strExpoVal.u4HWSensorMaxGain;
			fAGain = handle->strExpoVal.u4HWSensorMaxGain;
		}
		if (fDGain > handle->strExpoVal.u4HWISPMaxGain) {
			fAGain = fDGain * fAGain / handle->strExpoVal.u4HWISPMaxGain;
			fDGain = handle->strExpoVal.u4HWISPMaxGain;
		}
	}

	AE_DBG(DBG_SENSOR, "[%s]fOuputSensorShutter/Gain/ISP Gain = %d/%f/%f \n", __FUNCTION__,
	       u4OutShutterUS, fAGain, fDGain);
	AE_DBG(DBG_SENSOR, "[%s]u4HWSensorMaxGain = %d, u4HWISPMaxGain = %d\n", __FUNCTION__,
	       handle->strExpoVal.u4HWSensorMaxGain, handle->strExpoVal.u4HWISPMaxGain);
	pExpo->i4TVxBASE = US2TV(u4OutShutterUS);
	pExpo->i4SSVxBASE = GAIN2SV(fAGain);
	pExpo->i4DSVxBASE = GAIN2SV(fDGain * fAGain / 1024) - pExpo->i4SSVxBASE;
	pExpo->i4BVxBASE = pExpo->i4AVxBASE + pExpo->i4TVxBASE - (pExpo->i4SSVxBASE + pExpo->i4DSVxBASE);
	return 0;
}

/* The table does not use the whole range of the lens. */
static inline bool pAE_FurtherLimitOnAperture(cam_ae_handle_t *handle)
{
	u32 MaxAperture = handle->strExpoVal.u4HWMaxAperture;
	u32 MinAperture = handle->strExpoVal.u4HWMinAperture;
	u32 u4NumPoints = pAE_GetExpTblMaxIdx(handle);

	return (u32)FN2AV(MinAperture) != handle->strCurExpoTbl.Points[0].i4AVxBASE ||
	       (u32)FN2AV(MaxAperture) != handle->strCurExpoTbl.Points[u4NumPoints - 1].i4AVxBASE;
}

/*
 * The aperture of the table next to i4AV: the first one not above it (Mode 0),
 * the last one not below it (1) or the nearest (2).
 */
static s32 pAE_FindClosestAV(cam_ae_handle_t *handle, s32 i4AV, u8 Mode)
{
	const AE_APEX_EXPO *Points = handle->strCurExpoTbl.Points;
	u32 u4NumPoints = pAE_GetExpTblMaxIdx(handle);
	u32 DiffMin = handle->strCurExpoTbl.Points[0].i4AVxBASE;
	int u4ThCnt = 0;
	int i;

	switch (Mode) {
	case 0:
		for (u4ThCnt = 0; u4ThCnt != u4NumPoints; u4ThCnt++)
			if (Points[u4ThCnt].i4AVxBASE <= i4AV)
				break;
		break;
	case 1:
		for (u4ThCnt = u4NumPoints - 1; u4ThCnt > 0; u4ThCnt--)
			if (Points[u4ThCnt].i4AVxBASE >= i4AV)
				break;
		break;
	case 2:
		for (i = 0; i != u4NumPoints; i++) {
			u32 u4Diff = ABS(Points[i].i4AVxBASE - i4AV);

			if (u4Diff < DiffMin) {
				DiffMin = u4Diff;
				u4ThCnt = i;
			}
		}
		break;
	}
	u4ThCnt = (u32)u4ThCnt > u4NumPoints - 1 ? u4NumPoints - 1 : MAX(u4ThCnt, 0);

	if ((u32)Points[u4ThCnt].i4AVxBASE > (u32)FN2AV(handle->strExpoVal.u4HWMinAperture))
		return (u32)FN2AV(handle->strExpoVal.u4HWMinAperture);
	if ((u32)Points[u4ThCnt].i4AVxBASE < (u32)FN2AV(handle->strExpoVal.u4HWMaxAperture))
		return (u32)FN2AV(handle->strExpoVal.u4HWMaxAperture);
	return Points[u4ThCnt].i4AVxBASE;
}

/* Finds the two points of the table on both sides of i4BVxBASE. */
static inline void pAE_CalApexTblIdx(cam_ae_handle_t *handle, s32 i4BVxBASE, AE_CAL_EXPO *pCalExpo)
{
	const AE_APEX_EXPO *Points = handle->strCurExpoTbl.Points;
	u32 u4Total = handle->strCurExpoTbl.u4NumPoints;
	u32 u4NumPoints = pAE_GetExpTblMaxIdx(handle);
	u32 i;

	if (i4BVxBASE >= Points[0].i4BVxBASE) {
		pCalExpo->u4Upper = pCalExpo->u4Lower = 0;
	} else if (i4BVxBASE <= Points[u4NumPoints - 1].i4BVxBASE) {
		if (handle->eFPSCtrl == eFPS_FLOAT_WO_STEP) {
			if (i4BVxBASE <= Points[u4Total].i4BVxBASE) {
				pCalExpo->u4Upper = pCalExpo->u4Lower = u4Total;
			} else {
				pCalExpo->u4Upper = u4NumPoints - 1;
				pCalExpo->u4Lower = u4Total;
			}
		} else {
			pCalExpo->u4Upper = pCalExpo->u4Lower = u4NumPoints - 1;
		}
	} else {
		for (i = 0; i != u4NumPoints; i++) {
			if (i4BVxBASE < Points[i].i4BVxBASE && i4BVxBASE >= Points[i + 1].i4BVxBASE) {
				pCalExpo->u4Upper = i;
				pCalExpo->u4Lower = i + 1;
				break;
			}
		}
	}
	AE_DBG(DBG_SENSOR, "[%s] i4BV:%d, Total:%d, pUpper:%d (%d), pLower:%d (%d), \n", __FUNCTION__,
	       (int)i4BVxBASE, u4Total, pCalExpo->u4Upper, (int)Points[pCalExpo->u4Upper].i4BVxBASE,
	       pCalExpo->u4Lower, (int)Points[pCalExpo->u4Lower].i4BVxBASE);
}

static inline u32 pAE_CalIntpApex(cam_ae_handle_t *handle, s32 i4BVxBASE, AE_CAL_EXPO *pCalExpo, AE_APEX_EXPO *pOutExpo)
{
	const AE_APEX_EXPO *Points = handle->strCurExpoTbl.Points;
	s32 i4X1, i4X2;

	pCalExpo->i4TargetBV = i4BVxBASE;
	pAE_CalApexTblIdx(handle, i4BVxBASE, pCalExpo);
	i4X1 = Points[pCalExpo->u4Lower].i4BVxBASE;
	i4X2 = Points[pCalExpo->u4Upper].i4BVxBASE;
	pOutExpo->i4AVxBASE = UInterp(i4X1, i4X2, Points[pCalExpo->u4Lower].i4AVxBASE,
				      Points[pCalExpo->u4Upper].i4AVxBASE, i4BVxBASE);
	pOutExpo->i4TVxBASE = UInterp(i4X1, i4X2, Points[pCalExpo->u4Lower].i4TVxBASE,
				      Points[pCalExpo->u4Upper].i4TVxBASE, i4BVxBASE);
	pOutExpo->i4SSVxBASE = UInterp(i4X1, i4X2, Points[pCalExpo->u4Lower].i4SSVxBASE,
				       Points[pCalExpo->u4Upper].i4SSVxBASE, i4BVxBASE);
	pOutExpo->i4DSVxBASE = UInterp(i4X1, i4X2, Points[pCalExpo->u4Lower].i4DSVxBASE,
				       Points[pCalExpo->u4Upper].i4DSVxBASE, i4BVxBASE);
	pOutExpo->i4BVxBASE = i4BVxBASE;
	AE_DBG(DBG_SENSOR, "[%s] pOutExpo->i4BVxBASE:%d, i4AV:%d, i4TV:%d, i4SSV:%d, i4DSV:%d,\n", __FUNCTION__,
	       (int)pOutExpo->i4BVxBASE, (int)pOutExpo->i4AVxBASE, (int)pOutExpo->i4TVxBASE,
	       (int)pOutExpo->i4SSVxBASE, (int)pOutExpo->i4DSVxBASE);
	return 0;
}

/* Sets *pOut to i4Val kept in i4Min ... i4Max and returns what was cut off. */
static inline s32 pAE_SetInRange(s32 *pOut, s32 i4Val, s32 i4Min, s32 i4Max)
{
	*pOut = i4Val < i4Min ? i4Min : MIN(i4Val, i4Max);
	return i4Val - *pOut;
}

/* Changes the aperture to i4NewAV and makes up for it with shutter, sensor gain and ISP gain. */
static inline void pAE_ApplyNewAV(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpo, s32 i4NewAV, const char *func)
{
	const AE_APEX_EXPO *pFirst = &handle->strCurExpoTbl.Points[0];
	const AE_APEX_EXPO *pLast = &handle->strCurExpoTbl.Points[pAE_GetExpTblMaxIdx(handle) - 1];
	AE_APEX_EXPO strInputExpo = *pOutExpo;
	s32 i4AVDiff = i4NewAV - strInputExpo.i4AVxBASE;

	pOutExpo->i4AVxBASE = i4NewAV;
	i4AVDiff = pAE_SetInRange(&pOutExpo->i4TVxBASE, strInputExpo.i4TVxBASE - i4AVDiff,
				  pLast->i4TVxBASE, pFirst->i4TVxBASE);
	i4AVDiff = pAE_SetInRange(&pOutExpo->i4SSVxBASE, strInputExpo.i4SSVxBASE - i4AVDiff,
				  pFirst->i4SSVxBASE, pLast->i4SSVxBASE);
	/* One more step of ISP gain than the table has. */
	i4AVDiff = pAE_SetInRange(&pOutExpo->i4DSVxBASE, strInputExpo.i4DSVxBASE + i4AVDiff,
				  pFirst->i4DSVxBASE, pLast->i4DSVxBASE + APEX_BASE);
	pOutExpo->i4BVxBASE = pOutExpo->i4AVxBASE + pOutExpo->i4TVxBASE -
			      (pOutExpo->i4SSVxBASE + pOutExpo->i4DSVxBASE);
	if (i4AVDiff != 0) {
		AE_ERR_("MAV:%d, Max/Min TV:%d,%d, SSV:%d,%d, DSV:%d,%d, AV:%d,%d, AV/TV/SV Input:%d,%d,%d Output:%d,%d,%d\n",
			(int)handle->strManualExp.i4AVxBASE, (int)pFirst->i4TVxBASE, (int)pLast->i4TVxBASE,
			(int)pLast->i4SSVxBASE, (int)pFirst->i4SSVxBASE, (int)pLast->i4DSVxBASE,
			(int)pFirst->i4DSVxBASE, (int)pLast->i4AVxBASE, (int)pFirst->i4AVxBASE,
			(int)strInputExpo.i4AVxBASE, (int)strInputExpo.i4TVxBASE,
			(int)(strInputExpo.i4SSVxBASE + strInputExpo.i4DSVxBASE), (int)pOutExpo->i4AVxBASE,
			(int)pOutExpo->i4TVxBASE, (int)(pOutExpo->i4SSVxBASE + pOutExpo->i4DSVxBASE));
		AE_ERR_("[%s] i4AVDiff:%d\n", func, (int)i4AVDiff);
	}
}

/*
 * Shares out the step i4AV of an aperture change: *pRes is what shutter, sensor
 * gain and ISP gain can take of it, and becomes what they do take. Returns the rest.
 */
static inline s32 pAE_ShareRes(s32 i4AV, AE_APEX_EXPO *pRes)
{
	s32 i4TV = -i4AV, i4SSV = 0, i4DSV = 0, i4Delta = 0;

	if (ABS(i4TV) >= pRes->i4TVxBASE) {
		i4TV = -pRes->i4TVxBASE;
		i4SSV = pRes->i4TVxBASE - i4AV;
	}
	if (ABS(i4SSV) >= pRes->i4SSVxBASE) {
		i4DSV = i4SSV - pRes->i4SSVxBASE;
		i4SSV = pRes->i4SSVxBASE;
	}
	if (ABS(i4DSV) >= pRes->i4DSVxBASE) {
		i4Delta = i4DSV - pRes->i4DSVxBASE;
		i4DSV = pRes->i4DSVxBASE;
	}
	pRes->i4TVxBASE = i4TV;
	pRes->i4SSVxBASE = i4SSV;
	pRes->i4DSVxBASE = i4DSV;
	return i4Delta;
}

/*
 * Automatic exposure keeps to apertures of the table: between two points it
 * takes the one of either point, when shutter and gains can make up for it.
 */
static inline u32 pAE_CalApexAuto2(cam_ae_handle_t *handle, u32 u4Lower, u32 u4Upper, AE_APEX_EXPO *pOutExpo)
{
	const AE_APEX_EXPO *pUpper = &handle->strCurExpoTbl.Points[u4Upper];
	const AE_APEX_EXPO *pLower = &handle->strCurExpoTbl.Points[u4Lower];
	AE_APEX_EXPO strOut = { 0 };
	AE_APEX_EXPO strResL, strResU;
	s32 i4Delta = 0;

	if (pAE_FurtherLimitOnAperture(handle)) {
		pAE_ApplyNewAV(handle, pOutExpo, pAE_FindClosestAV(handle, pOutExpo->i4AVxBASE, 2), __FUNCTION__);
	} else if (pUpper->i4AVxBASE != pLower->i4AVxBASE) {
		strResU.i4AVxBASE = pUpper->i4AVxBASE - pOutExpo->i4AVxBASE;
		strResU.i4TVxBASE = pUpper->i4TVxBASE - pOutExpo->i4TVxBASE;
		strResU.i4SSVxBASE = pOutExpo->i4SSVxBASE - pUpper->i4SSVxBASE;
		strResU.i4DSVxBASE = pOutExpo->i4DSVxBASE - pUpper->i4DSVxBASE;
		strResL.i4AVxBASE = pOutExpo->i4AVxBASE - pLower->i4AVxBASE;
		strResL.i4TVxBASE = pOutExpo->i4TVxBASE - pLower->i4TVxBASE;
		strResL.i4SSVxBASE = pLower->i4SSVxBASE - pOutExpo->i4SSVxBASE;
		strResL.i4DSVxBASE = pLower->i4DSVxBASE - pOutExpo->i4DSVxBASE + 16384;

		if (strResL.i4TVxBASE + strResL.i4SSVxBASE + strResL.i4DSVxBASE >= strResU.i4AVxBASE &&
		    strResL.i4SSVxBASE + strResL.i4DSVxBASE >= 8192) {
			strOut = strResL;
			strOut.i4AVxBASE = strResU.i4AVxBASE;
			i4Delta = pAE_ShareRes(strOut.i4AVxBASE, &strOut);
			pOutExpo->i4TVxBASE += strOut.i4TVxBASE;
			pOutExpo->i4SSVxBASE += strOut.i4SSVxBASE;
			pOutExpo->i4DSVxBASE += strOut.i4DSVxBASE;
			pOutExpo->i4AVxBASE = pUpper->i4AVxBASE;
		} else if (strResU.i4TVxBASE + strResU.i4SSVxBASE + strResU.i4DSVxBASE >= strResL.i4AVxBASE &&
			   strResU.i4SSVxBASE + strResU.i4DSVxBASE >= 16384) {
			strOut = strResU;
			strOut.i4AVxBASE = strResL.i4AVxBASE;
			i4Delta = pAE_ShareRes(strOut.i4AVxBASE, &strOut);
			pOutExpo->i4TVxBASE -= strOut.i4TVxBASE;
			pOutExpo->i4SSVxBASE -= strOut.i4SSVxBASE;
			pOutExpo->i4DSVxBASE -= strOut.i4DSVxBASE;
			pOutExpo->i4AVxBASE = pLower->i4AVxBASE;
		}
	}
	pOutExpo->i4BVxBASE = pOutExpo->i4AVxBASE + pOutExpo->i4TVxBASE - (pOutExpo->i4SSVxBASE + pOutExpo->i4DSVxBASE);
	AE_DBG(DBG_SENSOR, "[%s] Band:%d, PredY/TargetY/CurY: %d,%d,%d IntpBV:%d, i4Delta:%d, ResOut:%d,%d,%d,%d\n",
	       __FUNCTION__, handle->eFlicker, handle->u4PredY, handle->u4SceneTarget, handle->u4CurY,
	       (int)pOutExpo->i4BVxBASE, (int)i4Delta, (int)strOut.i4AVxBASE, (int)strOut.i4TVxBASE,
	       (int)strOut.i4SSVxBASE, (int)strOut.i4DSVxBASE);
	AE_DBG(DBG_SENSOR, "[%s] pOutExpo->i4BVxBASE:%d, i4AV:%d, i4TV:%d, i4SSV:%d, i4DSV:%d,\n", __FUNCTION__,
	       (int)pOutExpo->i4BVxBASE, (int)pOutExpo->i4AVxBASE, (int)pOutExpo->i4TVxBASE,
	       (int)pOutExpo->i4SSVxBASE, (int)pOutExpo->i4DSVxBASE);
	return 0;
}

/* The user sets the aperture. */
static inline s32 pAE_CalApexAV2(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpo)
{
	s32 i4MinAV = handle->strCurExpoTbl.Points[pAE_GetExpTblMaxIdx(handle) - 1].i4AVxBASE;
	s32 i4MaxAV = handle->strCurExpoTbl.Points[0].i4AVxBASE;

	handle->strManualExp.i4AVxBASE = CLAMP(handle->strManualExp.i4AVxBASE, i4MinAV, i4MaxAV);
	pAE_ApplyNewAV(handle, pOutExpo, pAE_FindClosestAV(handle, handle->strManualExp.i4AVxBASE, 2), __FUNCTION__);
	return 0;
}

/* The user sets the gain; the shutter makes up for it first, then the aperture. */
static inline u32 pAE_CalApexSV2(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpo)
{
	const AE_APEX_EXPO *pFirst = &handle->strCurExpoTbl.Points[0];
	const AE_APEX_EXPO *pLast = &handle->strCurExpoTbl.Points[pAE_GetExpTblMaxIdx(handle) - 1];
	AE_APEX_EXPO strInputExpo = *pOutExpo;
	s32 i4Sum = strInputExpo.i4TVxBASE + strInputExpo.i4AVxBASE;
	s32 i4Max = pFirst->i4SSVxBASE + pFirst->i4BVxBASE + pFirst->i4DSVxBASE;
	s32 i4Min = pLast->i4SSVxBASE + pLast->i4BVxBASE + pLast->i4DSVxBASE;
	s32 i4SVDiff, i4NewAV, i4TV;

	handle->strManualExp.i4SSVxBASE = CLAMP(handle->strManualExp.i4SSVxBASE, pFirst->i4SSVxBASE, pLast->i4SSVxBASE);
	handle->strManualExp.i4DSVxBASE = CLAMP(handle->strManualExp.i4DSVxBASE, pFirst->i4DSVxBASE, pLast->i4DSVxBASE);
	i4SVDiff = handle->strManualExp.i4SSVxBASE + handle->strManualExp.i4DSVxBASE -
		   (strInputExpo.i4SSVxBASE + strInputExpo.i4DSVxBASE);
	pOutExpo->i4SSVxBASE = CLAMP(handle->strManualExp.i4SSVxBASE, pFirst->i4SSVxBASE, pLast->i4SSVxBASE);
	pOutExpo->i4DSVxBASE = CLAMP(handle->strManualExp.i4DSVxBASE, pFirst->i4DSVxBASE, pLast->i4DSVxBASE);
	if (i4SVDiff + i4Sum > i4Max)
		i4SVDiff = i4Max - i4Sum;
	if (i4Sum + i4SVDiff < i4Min)
		i4SVDiff = i4Min - i4Sum;

	i4TV = strInputExpo.i4TVxBASE + i4SVDiff;
	if (i4TV < pLast->i4TVxBASE || i4TV > pFirst->i4TVxBASE)
		i4NewAV = pAE_FindClosestAV(handle, strInputExpo.i4AVxBASE + i4SVDiff, i4SVDiff >= 0);
	else
		i4NewAV = pAE_FindClosestAV(handle, strInputExpo.i4AVxBASE, 2);
	pOutExpo->i4AVxBASE = i4NewAV;
	/* The shutter takes back what the aperture changed, so the exposure stays the same. */
	i4TV -= i4NewAV - strInputExpo.i4AVxBASE;
	pAE_SetInRange(&pOutExpo->i4TVxBASE, i4TV, pLast->i4TVxBASE, pFirst->i4TVxBASE);
	pOutExpo->i4BVxBASE = pOutExpo->i4AVxBASE + pOutExpo->i4TVxBASE - (pOutExpo->i4SSVxBASE + pOutExpo->i4DSVxBASE);
	return 0;
}

/* The user sets the shutter; the gain makes up for it first, then the aperture. */
static inline u32 pAE_CalApexTV(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpo)
{
	const AE_APEX_EXPO *pFirst = &handle->strCurExpoTbl.Points[0];
	const AE_APEX_EXPO *pLast = &handle->strCurExpoTbl.Points[pAE_GetExpTblMaxIdx(handle) - 1];
	AE_APEX_EXPO strInputExpo = *pOutExpo;
	s32 i4Sum = strInputExpo.i4AVxBASE + strInputExpo.i4TVxBASE;
	s32 i4InputSV = strInputExpo.i4SSVxBASE + strInputExpo.i4DSVxBASE;
	s32 i4MinSV = pFirst->i4SSVxBASE + pFirst->i4DSVxBASE;
	s32 i4MaxSV = pLast->i4SSVxBASE + pLast->i4DSVxBASE;
	s32 i4TVDiff, i4SV, i4NewAV;

	handle->strManualExp.i4TVxBASE = CLAMP(handle->strManualExp.i4TVxBASE, pLast->i4TVxBASE, pFirst->i4TVxBASE);
	i4TVDiff = handle->strManualExp.i4TVxBASE - strInputExpo.i4TVxBASE;
	if (i4TVDiff + i4Sum > pFirst->i4BVxBASE + i4MinSV)
		i4TVDiff = pFirst->i4BVxBASE + i4MinSV - i4Sum;
	if (i4Sum + i4TVDiff < pLast->i4BVxBASE + i4MaxSV)
		i4TVDiff = pLast->i4BVxBASE + i4MaxSV - i4Sum;
	pOutExpo->i4TVxBASE = strInputExpo.i4TVxBASE + i4TVDiff;

	i4SV = i4InputSV + i4TVDiff;
	if (i4SV < i4MinSV || i4SV > i4MaxSV)
		i4NewAV = pAE_FindClosestAV(handle, strInputExpo.i4AVxBASE - i4TVDiff, i4TVDiff <= 0);
	else
		i4NewAV = pAE_FindClosestAV(handle, strInputExpo.i4AVxBASE, 2);
	i4TVDiff += i4NewAV - strInputExpo.i4AVxBASE;
	pOutExpo->i4AVxBASE = i4NewAV;

	i4SV = i4InputSV + i4TVDiff;
	if (i4SV < i4MinSV) {
		i4TVDiff = i4SV - i4MinSV;
		pOutExpo->i4SSVxBASE = pFirst->i4SSVxBASE;
		pOutExpo->i4DSVxBASE = pFirst->i4DSVxBASE;
	} else if (i4SV > i4MaxSV) {
		i4TVDiff = i4SV - i4MaxSV;
		pOutExpo->i4SSVxBASE = pLast->i4SSVxBASE;
		pOutExpo->i4DSVxBASE = pLast->i4DSVxBASE;
	} else {
		pOutExpo->i4DSVxBASE += pAE_SetInRange(&pOutExpo->i4SSVxBASE, strInputExpo.i4SSVxBASE + i4TVDiff,
						       pFirst->i4SSVxBASE, pLast->i4SSVxBASE);
		i4TVDiff = 0;
	}
	pOutExpo->i4BVxBASE = pOutExpo->i4AVxBASE + pOutExpo->i4TVxBASE - (pOutExpo->i4SSVxBASE + pOutExpo->i4DSVxBASE);
	if (i4TVDiff != 0) {
		AE_ERR_("[%s]MTV: %d, Max/Min SV:%d,%d, AV/TV/SV Input:%d,%d,%d Output:%d,%d,%d\n", __FUNCTION__,
			(int)handle->strManualExp.i4TVxBASE, (int)i4MaxSV, (int)i4MinSV, (int)strInputExpo.i4AVxBASE,
			(int)strInputExpo.i4TVxBASE, (int)i4InputSV, (int)pOutExpo->i4AVxBASE,
			(int)pOutExpo->i4TVxBASE, (int)(pOutExpo->i4SSVxBASE + pOutExpo->i4DSVxBASE));
		AE_ERR("i4TVDiff:%d\n", (int)i4TVDiff);
	}
	return 0;
}

/* One step from luminance i4CurY towards i4Target: at least the stable threshold, never past the target. */
static inline s32 pAE_SmoothStep(cam_ae_handle_t *handle, s32 i4CurY, s32 i4Target, s32 *pDiff, s32 *pMin)
{
	s32 i4Diff = i4Target - i4CurY;
	s32 i4Ratio, i4Min, i4RatioDiff;

	handle->strConvRatio.i4X[1] = i4Target;
	handle->strConvRatio.i4X[2] = i4Target;
	handle->u2CnvgRatio = MAX(UNInterp(handle->strConvRatio, handle->u4CurY), 10);
	i4Ratio = handle->u2CnvgRatio;
	i4Min = (i4Ratio * MAX(handle->u2ConvIntoStableThd, handle->u2ConvOutStableThd)) >> 10;
	i4Min = MAX(i4Min, 1);
	i4RatioDiff = i4Diff * i4Ratio / 1024;
	if (ABS(i4RatioDiff) < i4Min && ABS(i4Diff) != 0)
		i4RatioDiff = MIN(ABS(i4Diff), i4Min) * (i4Diff > 0 ? 1 : -1);
	*pDiff = i4Diff;
	*pMin = i4Min;
	return i4RatioDiff;
}

/* The change of exposure for this frame, as a BV difference. */
static inline s32 pAE_CalSmoothExpo(cam_ae_handle_t *handle)
{
	s32 i4Target = handle->u4SceneTarget;
	s32 i4CurY = handle->u4CurY;
	s32 i4NewTarget, i4RatioDiff, i4Diff, i4Min, i4DeltaBV;

	if (handle->i4EVCompValue != 0) {
		if (i4Target * pow(2, handle->i4EVCompValue / APEX_BASE) > 255)
			i4Target = 255;
		else
			i4Target = i4Target * pow(2, handle->i4EVCompValue / APEX_BASE);
	}

	i4RatioDiff = pAE_SmoothStep(handle, i4CurY, i4Target, &i4Diff, &i4Min);
	if (handle->bOneShot == TRUE || handle->bDoFastAE) {
		handle->bDoFastAE = FALSE;
		i4NewTarget = i4Target;
	} else {
		i4NewTarget = i4CurY + i4RatioDiff;
	}

	/* With an infrared channel the target is held below the level at which a channel saturates. */
	if (handle->isp->isp_drv->isp8_cfg->reg_hist_ir_en) {
		u32 u4CurY = MAX(handle->u4CurY, 1);
		int i4IRMax, i4TotalMax, i4Pre, i4Need, i4Limit;
		u32 u4Ratio, u4IRTarget;

		if (handle->eScene == AE_SCENE_NIGHT) {
			handle->u2IRMaxLimit = 999;
			handle->u2TotalMaxLimit = 999;
		} else {
			handle->u2IRMaxLimit = handle->u2IRMaxLimitBackup;
			handle->u2TotalMaxLimit = handle->u2TotalMaxLimitBackup;
		}
		i4IRMax = handle->u2IRMaxLimit;
		i4TotalMax = handle->u2TotalMaxLimit;
		i4Pre = handle->u2IRFeedBakckRatioPre;
		i4Need = (u32)i4Target * 10000 / u4CurY;
		u4Ratio = MAX((u32)(i4IRMax * 10000) / handle->strToneBalance.u4StsIRTop,
			      (u32)(i4TotalMax * 10000) /
			      (handle->strToneBalance.u4StsRGBRawTop + handle->strToneBalance.u4StsIRTop));
		i4Limit = i4Need * 10000 / i4Pre;
		i4Limit = MIN((int)u4Ratio, i4Limit);
		i4Limit = i4Limit * 10000 / i4Need * i4Pre / 10000;
		i4Limit = MAX(i4Limit, handle->u2IRFeedBakckRatioMinLimit);
		handle->u2IRFeedBakckRatio = MIN(i4Limit, 10000);
		u4IRTarget = u4CurY * (u32)(i4Need * handle->u2IRFeedBakckRatio / i4Pre) / 10000;

		i4RatioDiff = pAE_SmoothStep(handle, i4CurY, u4IRTarget, &i4Diff, &i4Min);
		i4NewTarget = i4CurY + i4RatioDiff;
		handle->u2IRFeedBakckRatio = i4NewTarget * handle->u2IRFeedBakckRatio / (int)u4IRTarget;
	}
	handle->u4PredY = i4NewTarget;
	/* A convergence ratio above 1024, or the infrared limit, can lead out of the table. */
	i4DeltaBV = Log2LumxBASE[CLAMP(i4NewTarget, 0, 511)] - Log2LumxBASE[i4CurY];
	AE_DBG(DBG_SENSOR, "[%s] i4NewTarget/Target/CurY:%d, %d, %d, i4RatioDiff:%d (%d), i4Diff:%d, i4Min:%d, i4Ratio:%d \n",
	       __FUNCTION__, (int)i4NewTarget, (int)i4Target, (int)i4CurY, (int)i4RatioDiff,
	       (int)i4DeltaBV, (int)i4Diff, (int)i4Min, handle->u2CnvgRatio);
	return i4DeltaBV;
}

#define EQ_U32(a, b) ((u32)(a) == (u32)(b))
#define FLIMIT(v, lo, hi) MIN(MAX(v, lo), hi)

/* Keeps strNextExpo in the limits set for shutter and gains. */
static inline void pAE_LimitMinMax(cam_ae_handle_t *handle)
{
	AE_APEX_EXPO *pExpo = &handle->strNextExpo;
	float fMinISPGain = handle->strExpoVal.u4MinISPGain;
	float fMaxISPGain = handle->strExpoVal.u4MaxISPGain;
	float fMinSensorGain = handle->strExpoVal.u4MinSensorGain;
	float fMaxSensorGain = handle->strExpoVal.u4MaxSensorGain;
	float fMinShutter = handle->strExpoVal.u4MinShutter;
	float fMaxShutter = handle->strExpoVal.u4MaxShutter;
	float fUSec, fTotalGain, fAGain, fDGain, fExpo;
	float fNewUSec, fNewAGain, fNewDGain;
	u32 u4USec, u4BSUnit, u4Gain;

	if (handle->eExpMode == AE_MODE_M)
		return;

	fUSec = TV2US(pExpo->i4TVxBASE);
	fTotalGain = SV2GAIN(pExpo->i4SSVxBASE + pExpo->i4DSVxBASE);
	fAGain = SV2GAIN(pExpo->i4SSVxBASE);
	fDGain = fTotalGain * 1024 / MAX(fAGain, 1024.0f);
	fDGain = MAX(fDGain, 1024.0f);
	fExpo = fUSec * fTotalGain * 1024;
	AE_DBG(DBG_EXPO, "[%s] OLD---strCurExpo->i4BVxBASE:%d, i4AV:%d, i4TV:%d, i4SSV:%d, i4DSV:%d,\n", __FUNCTION__,
	       (int)pExpo->i4BVxBASE, (int)pExpo->i4AVxBASE, (int)pExpo->i4TVxBASE,
	       (int)pExpo->i4SSVxBASE, (int)pExpo->i4DSVxBASE);

	fNewAGain = FLIMIT(fAGain, fMinSensorGain, fMaxSensorGain);
	fNewDGain = FLIMIT(fDGain, fMinISPGain, fMaxISPGain);
	switch (handle->eExpMode) {
	case AE_MODE_A:
	case AE_MODE_AV:
		fNewUSec = fExpo / (fNewAGain * fNewDGain);
		fNewUSec = FLIMIT(fNewUSec, fMinShutter, fMaxShutter);
		fNewAGain = fExpo / (fNewDGain * fNewUSec);
		fNewAGain = FLIMIT(fNewAGain, fMinSensorGain, fMaxSensorGain);
		fNewDGain = fExpo / (fNewUSec * fNewAGain);
		fNewDGain = FLIMIT(fNewDGain, fMinISPGain, fMaxISPGain);
		break;
	case AE_MODE_SV:
		fNewAGain = fAGain;
		fNewDGain = fDGain;
		fNewUSec = fExpo / (fNewDGain * fNewAGain);
		fNewUSec = FLIMIT(fNewUSec, fMinShutter, fMaxShutter);
		break;
	case AE_MODE_TV:
		fNewUSec = fUSec;
		fNewAGain = fExpo / (fNewDGain * fUSec);
		fNewAGain = FLIMIT(fNewAGain, fMinSensorGain, fMaxSensorGain);
		fNewDGain = fExpo / (fNewAGain * fUSec);
		fNewDGain = FLIMIT(fNewDGain, fMinISPGain, fMaxISPGain);
		break;
	default:
		fNewUSec = 0;
		fNewAGain = 0;
		fNewDGain = 0;
		break;
	}

	u4USec = fNewUSec;
	u4BSUnit = handle->eFlicker == BANDING_60HZ ? 8333 : 10000;
	if (u4USec != (u32)fUSec && handle->eFlickerMode != AE_FLICKER_DISABLE &&
	    handle->eExpMode != AE_MODE_TV && handle->eExpMode != AE_MODE_M) {
		if (u4USec < u4BSUnit) {
			u4Gain = GAIN_1X;
		} else {
			u4BSUnit = MAX(u4BSUnit * (u4USec / u4BSUnit), 1);
			u4Gain = (u4USec << 10) / u4BSUnit;
			u4USec = u4BSUnit;
		}
		if (u4Gain * fNewAGain / 1024 <= fMaxSensorGain) {
			fNewUSec = u4USec;
			fNewAGain = (double)u4Gain * fNewAGain / 1024;
		} else if (fNewDGain * u4Gain / 1024 <= fMaxISPGain) {
			fNewUSec = u4USec;
			fNewDGain = (double)u4Gain * fNewDGain / 1024;
		} else {
			AE_DBG(DBG_EXPO, "[%s]----Can not do DeBanding when limit Min/Max Gain! Shuuter/Sensor/ISP min/max (%d,%d)/(%d,%d)/(%d,%d)\n",
			       __FUNCTION__, (u32)fMinShutter, (u32)fMaxShutter, (u32)fMinSensorGain,
			       (u32)fMaxSensorGain, (u32)fMinISPGain, (u32)fMaxISPGain);
		}
	}

	handle->strExpoVal.bLimited = EQ_U32(fNewAGain, fMinSensorGain) || EQ_U32(fNewAGain, fMaxSensorGain) ||
				      EQ_U32(fNewDGain, fMinISPGain) || EQ_U32(fNewDGain, fMaxISPGain) ||
				      EQ_U32(fNewUSec, fMinShutter) || EQ_U32(fNewUSec, fMaxShutter);
	pExpo->i4TVxBASE = US2TV(fNewUSec);
	pExpo->i4SSVxBASE = GAIN2SV(fNewAGain);
	pExpo->i4DSVxBASE = GAIN2SV(fNewDGain * fNewAGain / 1024) - pExpo->i4SSVxBASE;
	pExpo->i4BVxBASE = pExpo->i4AVxBASE + pExpo->i4TVxBASE - (pExpo->i4SSVxBASE + pExpo->i4DSVxBASE);
	AE_DBG(DBG_EXPO, "[%s] NEW---strCurExpo->i4BVxBASE:%d, i4AV:%d, i4TV:%d, i4SSV:%d, i4DSV:%d,\n", __FUNCTION__,
	       (int)pExpo->i4BVxBASE, (int)pExpo->i4AVxBASE, (int)pExpo->i4TVxBASE,
	       (int)pExpo->i4SSVxBASE, (int)pExpo->i4DSVxBASE);
	AE_DBG(DBG_EXPO, "[%s]----Old %.4f/%.4f/%.4f, New:%.4f/%.4f/%.4f \n", __FUNCTION__,
	       fUSec, fAGain, fDGain, fNewUSec, fNewAGain, fNewDGain);
	AE_DBG(DBG_EXPO, "[%s]----Shutter min/max: %.4f/%.4f  ,Sensor Gain min/max: %.4f/%.4f  ,ISP Gain min/max:%.4f/%.4f\n",
	       __FUNCTION__, fMinShutter, fMaxShutter, fMinSensorGain, fMaxSensorGain, fMinISPGain, fMaxISPGain);
}

/* Works out the exposure of the next frame from that of this one. */
static int pAE_CalPvExpo(cam_ae_handle_t *handle, AE_APEX_EXPO *pCurExpo, AE_APEX_EXPO *pNextExpo)
{
	s32 i4SmoothedDeltaEv = pAE_CalSmoothExpo(handle);
	s32 i4TargetBV;

	handle->i4DeltaEV = i4SmoothedDeltaEv;
	if (i4SmoothedDeltaEv == 0 && handle->bForceReCal != TRUE) {
		*pNextExpo = *pCurExpo;
		return 0;
	}

	handle->strPreExpo = *pCurExpo;
	i4TargetBV = pCurExpo->i4BVxBASE - i4SmoothedDeltaEv;
	i4TargetBV = MIN(i4TargetBV, handle->strCurExpoTbl.Points[0].i4BVxBASE);
	if (handle->eFPSCtrl == eFPS_FLOAT_WO_STEP)
		i4TargetBV = MAX(i4TargetBV, handle->strCurExpoTbl.Points[handle->strCurExpoTbl.u4NumPoints].i4BVxBASE);
	else
		i4TargetBV = MAX(i4TargetBV, handle->strCurExpoTbl.Points[pAE_GetExpTblMaxIdx(handle) - 1].i4BVxBASE);
	pAE_CalIntpApex(handle, i4TargetBV, &handle->strCalExpo, pNextExpo);

	switch (handle->eExpMode) {
	case AE_MODE_A:
		pAE_CalApexAuto2(handle, handle->strCalExpo.u4Lower, handle->strCalExpo.u4Upper, pNextExpo);
		pAE_DoDeBanding(handle, pNextExpo);
		break;
	case AE_MODE_AV:
		pAE_CalApexAV2(handle, pNextExpo);
		pAE_DoDeBanding(handle, pNextExpo);
		break;
	case AE_MODE_SV:
		pAE_CalApexSV2(handle, pNextExpo);
		pAE_DoDeBanding(handle, pNextExpo);
		break;
	case AE_MODE_TV:
		pAE_CalApexTV(handle, pNextExpo);
		break;
	case AE_MODE_M:
		pNextExpo->i4TVxBASE = handle->strManualExp.i4TVxBASE;
		pNextExpo->i4SSVxBASE = handle->strManualExp.i4SSVxBASE;
		pNextExpo->i4DSVxBASE = handle->strManualExp.i4DSVxBASE;
		pNextExpo->i4AVxBASE = handle->strManualExp.i4AVxBASE;
		break;
	}
	pAE_LimitMinMax(handle);
	AE_DBG(DBG_SENSOR, "[%s] NextExpo  i4TVxBASE: %d, i4SSVxBASE: %d, i4DSVxBASE: %d, i4AVxBASE:%d, i4BVxBASE:%d \n", __FUNCTION__,
	       (int)handle->strNextExpo.i4TVxBASE, (int)handle->strNextExpo.i4SSVxBASE,
	       (int)handle->strNextExpo.i4DSVxBASE, (int)handle->strNextExpo.i4AVxBASE,
	       (int)handle->strNextExpo.i4BVxBASE);
	return 0;
}

static int pAE_GetWDRRatio(cam_ae_handle_t *handle, u32 *pRatio)
{
	u32 Ratio = ((handle->strWDR.u4StsWDRDTFinalTarget << 10) + (handle->strWDR.u4StsWDRBTFinalTarget >> 1)) /
		    MAX(handle->strWDR.u4StsWDRBTFinalTarget, 1);

	if (pRatio)
		*pRatio = MAX(Ratio, 1024);
	AE_DBG(DBG_HIST, "[%s] Ratio:%d, BT/DT:%d,%d\n", __FUNCTION__, Ratio,
	       handle->strWDR.u4StsWDRBTFinalTarget, handle->strWDR.u4StsWDRDTFinalTarget);
	return 0;
}

static int pAE_GetWDREnable(cam_ae_handle_t *handle, bool *enable)
{
	*enable = handle->bEnableWDR;
	return 0;
}

static int pAE_SetWDREnable(cam_ae_handle_t *handle, bool enable)
{
	handle->bEnableWDR = enable;
	return 0;
}

/* Gives the sensor the frame rate of the exposure, when that is not fixed. */
static inline int pAE_UpdateSenFPS(cam_ae_handle_t *handle)
{
	static u32 u4PreSenFPS;
	u32 u4SenFPS = 0;
	u32 u4FPDIdx, u4USec;

	if (handle->eFPSCtrl == eFPS_FIX)
		return 0;
	if (handle->eFPSCtrl == eFPS_FLOAT_W_STEP) {
		u4FPDIdx = handle->strCalExpo.u4Lower;
		if (u4FPDIdx == handle->strCalExpo.u4Upper && u4FPDIdx == 0)
			u4FPDIdx = 1;
		u4USec = handle->strPlainExpoTbl.ExpoTbl[u4FPDIdx].u4USec;
		u4SenFPS = ((u4USec >> 1) + 1000000000) / u4USec;
		handle->sensor->sen_ctl.sen_SetFPS(handle->sensor, 1, u4SenFPS);
	} else if (handle->eFPSCtrl == eFPS_FLOAT_WO_STEP) {
		u4USec = handle->strExpoVal.u4SensorUSec;
		u4SenFPS = ((u4USec >> 1) + 1000000000) / u4USec;
		u4SenFPS = u4SenFPS < 1000 ? 1000 : MIN(u4SenFPS, handle->u4FPSGetFromSetFFPS);
		if (u4PreSenFPS != u4SenFPS && handle->sensor->sen_ctl.sen_SetFPS(handle->sensor, 1, u4SenFPS) != -1) {
			u4PreSenFPS = u4SenFPS;
			handle->u4CurFPS = u4SenFPS;
		}
	}
	AE_DBG(DBG_EXPO, "[%s] Ctrl:%d, FPS:%d\n", __FUNCTION__, handle->eFPSCtrl, u4SenFPS);
	return 0;
}

#define AE_APPLY_FMT "[%s] bAECalDone:%d, Stable:%d,BV:%d,CurY:%d,PredT:%d,SceneT:%d,Flicker:%d,FPS:%d, FnCnt:%d, [%d,%d,%d][%d,%d,%d] Usec:%d, AGain:%d, DGain:%d, FNx10:%d\n"

/* Takes over the gain of the frame that is out at u4FrameCnt. */
static inline void pAE_UpdateAppliedGain(cam_ae_handle_t *handle, u32 u4FrameCnt)
{
	if (MAX(handle->strExpoVal.uUsecDelayCnt + handle->strExpoVal.usec_delay,
		handle->strExpoVal.uAGainDelayCnt + handle->strExpoVal.gain_delay) == u4FrameCnt)
		handle->u4AppliedGain = handle->strExpoVal.u4TotalGain;
}

/* At the start of a frame: sets shutter and sensor gain when their turn has come. */
static int pAE_ApplyGainShutterVS(cam_ae_handle_t *handle)
{
	u32 FCnt = handle->isp->FrameState->u4FrameCnt;
	bool b_usec = handle->strExpoVal.usec_delay == FCnt;
	bool b_gain = handle->strExpoVal.gain_delay == FCnt;
	AE_HIST_SPEC strHistSpec;

	pAE_UpdateAppliedGain(handle, FCnt);
	if (handle->sensor && handle->state != AE_SM_PAUSE && handle->state != AE_SM_STOP &&
	    handle->eOpMode != AE_OP_CALI && handle->eOpMode != AE_OP_TUNING && handle->bAECalDone == TRUE) {
		if (b_gain) {
			handle->sensor->sen_ctl.sen_SetAEGain(handle->sensor, handle->strExpoVal.u4SensorGain);
			handle->strExpoVal.bAGainDone = TRUE;
		}
		if (b_usec) {
			handle->sensor->sen_ctl.sen_SetAEUSecs(handle->sensor, handle->strExpoVal.u4SensorUSec);
			handle->strExpoVal.bUSecDone = TRUE;
		}
		if (handle->pAE_CustomerApertureCBFunc)
			handle->pAE_CustomerApertureCBFunc(handle->strExpoVal.u4Fnx10, handle->pAE_CustomerApertureCBData);
		handle->strExpoVal.bApertureDone = TRUE;
	}
	handle->sensor->sen_ctl.sen_AEStatusNotify(handle->sensor, 1);
	pAE_UpdateSenFPS(handle);
	AE_DBG(DBG_EXPO, AE_APPLY_FMT, __FUNCTION__, handle->bAECalDone, handle->bStable, (int)handle->i4CurBV,
	       handle->u4CurY, handle->u4PredY, handle->u4SceneTarget, handle->eFlicker, handle->u4CurFPS,
	       FCnt, b_usec, b_gain, 0, handle->strExpoVal.usec_delay, handle->strExpoVal.gain_delay,
	       handle->strExpoVal.dgain_delay, handle->strExpoVal.u4SensorUSec, handle->strExpoVal.u4SensorGain,
	       handle->strExpoVal.u4ISPGain, handle->strExpoVal.u4Fnx10);

	if (handle->isp->FrameState->u4FrameCnt % 60 == 0 && (handle->uDbgLevel & DBG_HIST)) {
		memset(&strHistSpec, 0, sizeof(strHistSpec));
		strHistSpec.pHist = handle->strAEStat.u4Hist[1];
		strHistSpec.u4InputBins = 128;
		strHistSpec.u4OutputBins = 256;
		pAE_DoCDF(handle, &strHistSpec);
	}
	return 0;
}

#define AE_PRINT(fmt, ...) do { \
	if (g_log_fd) { \
		fprintf(g_log_fd, "[%s] " fmt, __FUNCTION__, ##__VA_ARGS__); \
		fflush(g_log_fd); \
	} else { \
		fprintf(stdout, "[%s] " fmt, __FUNCTION__, ##__VA_ARGS__); \
	} \
} while (0)

static int pAE_SetCalibrationData(cam_ae_handle_t *handle, AE_CALIDATA strCaliData)
{
	handle->strCaliData.i4AVOffset = strCaliData.i4AVOffset;
	handle->strCaliData.i4BVOffset = strCaliData.i4BVOffset;
	handle->strCaliData.u4ISO100Gain = strCaliData.u4ISO100Gain;
	handle->strCaliData.u4MinISO = strCaliData.u4MinISO;
	AE_PRINT("Calibration AVOffset:%d, i4BVOffset:%d, ISO100Gain:%d, MiniISO:%d\n",
		 (int)strCaliData.i4AVOffset, (int)strCaliData.i4BVOffset, strCaliData.u4ISO100Gain, strCaliData.u4MinISO);
	return 0;
}

static int pAE_GetDebugInfo(cam_ae_handle_t *handle, void *pDbgBuf)
{
	return 0;
}

static int pAE_SetDebugInfoByItem(cam_ae_handle_t *handle, u32 u4Item)
{
	pthread_mutex_lock(&handle->CmdMutex);
	switch (u4Item) {
	case DBG_AE_CALI_AVOFFSET:
		cfg_getcfgbyenum(DBG_AE_CALI_AVOFFSET, &handle->strCaliData.i4AVOffset);
		break;
	case DBG_AE_CALI_BVOFFSET:
		cfg_getcfgbyenum(DBG_AE_CALI_BVOFFSET, &handle->strCaliData.i4BVOffset);
		break;
	case DBG_AE_CALI_ISO100GAIN:
		cfg_getcfgbyenum(DBG_AE_CALI_ISO100GAIN, &handle->strCaliData.u4ISO100Gain);
		break;
	case DBG_AE_CALI_MINISO:
		cfg_getcfgbyenum(DBG_AE_CALI_MINISO, &handle->strCaliData.u4MinISO);
		break;
	case DBG_AE_CONV_INTO_STABLE_THD: {
		u16 u2ConvThd = 0;

		cfg_getcfgbyenum(DBG_AE_CONV_INTO_STABLE_THD, &u2ConvThd);
		handle->u2ConvIntoStableThd = u2ConvThd;
		break;
	}
	case DBG_AE_CONV_OUT_STABLE_THD: {
		u16 u2ConvThd = 0;

		cfg_getcfgbyenum(DBG_AE_CONV_OUT_STABLE_THD, &u2ConvThd);
		handle->u2ConvOutStableThd = u2ConvThd;
		break;
	}
	default:
		break;
	}
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAE_GetDebugInfoByItem(cam_ae_handle_t *handle, u32 u4Item)
{
	pthread_mutex_lock(&handle->CmdMutex);
	switch (u4Item) {
	case DBG_AE_CALI_AVOFFSET:
		cfg_setcfgbyenum(DBG_AE_CALI_AVOFFSET, &handle->strCaliData.i4AVOffset);
		break;
	case DBG_AE_CALI_BVOFFSET:
		cfg_setcfgbyenum(DBG_AE_CALI_BVOFFSET, &handle->strCaliData.i4BVOffset);
		break;
	case DBG_AE_CALI_ISO100GAIN:
		cfg_setcfgbyenum(DBG_AE_CALI_ISO100GAIN, &handle->strCaliData.u4ISO100Gain);
		break;
	case DBG_AE_CALI_MINISO:
		cfg_setcfgbyenum(DBG_AE_CALI_MINISO, &handle->strCaliData.u4MinISO);
		break;
	case DBG_AE_AV:
		cfg_setcfgbyenum(DBG_AE_AV, &handle->strCurExpo.i4AVxBASE);
		break;
	case DBG_AE_TV:
		cfg_setcfgbyenum(DBG_AE_TV, &handle->strCurExpo.i4TVxBASE);
		break;
	case DBG_AE_BV:
		cfg_setcfgbyenum(DBG_AE_BV, &handle->strCurExpo.i4BVxBASE);
		break;
	case DBG_AE_ASV:
		cfg_setcfgbyenum(DBG_AE_ASV, &handle->strExpoVal.u4SensorGain);
		break;
	case DBG_AE_DSV:
		cfg_setcfgbyenum(DBG_AE_DSV, &handle->strExpoVal.u4ISPGain);
		break;
	case DBG_AE_CONV_INTO_STABLE_THD:
		AE_PRINT("u2ConvThd:%d\n", handle->u2ConvIntoStableThd);
		cfg_setcfgbyenum(DBG_AE_CONV_INTO_STABLE_THD, &handle->u2ConvIntoStableThd);
		break;
	case DBG_AE_CONV_OUT_STABLE_THD:
		AE_PRINT("u2ConvThd:%d\n", handle->u2ConvOutStableThd);
		cfg_setcfgbyenum(DBG_AE_CONV_OUT_STABLE_THD, &handle->u2ConvOutStableThd);
		break;
	default:
		break;
	}
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

/* Reads the settings of the tuning file, apart from those only shown there. */
static int pAE_GetParamFromCfg(cam_ae_handle_t *handle)
{
	AE_EXPO_TBL strCFGPlainTbl = { 0 };

	handle->uDbgLevel = property_get_int("ae.debug.level", 0);
	if (handle->uDbgLevel & DBG_LIMIT) {
		AE_PRINT("-SKIP- \n");
		return 0;
	}

	pthread_mutex_lock(&handle->CmdMutex);
	cfg_getcfgbyenum(DBG_AE_HIST_TYPE, &handle->eHistType);
	cfg_getcfgbyenum(DBG_AE_CALI_AVOFFSET, &handle->strCaliData.i4AVOffset);
	cfg_getcfgbyenum(DBG_AE_CALI_BVOFFSET, &handle->strCaliData.i4BVOffset);
	cfg_getcfgbyenum(DBG_AE_CALI_ISO100GAIN, &handle->strCaliData.u4ISO100Gain);
	cfg_getcfgbyenum(DBG_AE_CALI_MINISO, &handle->strCaliData.u4MinISO);

	cfg_getcfgbyenum(DBG_AE_DEFAULT_TARGET, &handle->u4Target);
	cfg_getcfgbyenum(DBG_AE_TARGET_LUT_NUM, &handle->strTargetLut.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_TARGET_LUT_Y, handle->strTargetLut.i4Y);
	cfg_getcfgbyenum(DBG_AE_TARGET_LUT_X, handle->strTargetLut.i4X);

	cfg_getcfgbyenum(DBG_AE_INIT_SHUTTER, &handle->u4InitShutter);
	cfg_getcfgbyenum(DBG_AE_INIT_GAIN, &handle->u4InitGain);
	cfg_getcfgbyenum(DBG_AE_INIT_FNUM, &handle->u4InitFNum);

	cfg_getcfgbyenum(DBG_AE_FPS_CTRL, &handle->eFPSCtrl);
	cfg_getcfgbyenum(DBG_AE_SHUTTER_COMP_GAIN, &handle->eShutterCompGain);
	cfg_getcfgbyenum(DBG_AE_SCENE_MODE, &handle->eSceneMode);
	cfg_getcfgbyenum(DBG_AE_SCENE, &handle->eScene);

	cfg_getcfgbyenum(DBG_AE_METERING_TYPE, &handle->strAEStat.eWinWght);
	cfg_getcfgbyenum(DBG_AE_FLICKER_MODE, &handle->eFlickerMode);
	cfg_getcfgbyenum(DBG_AE_FLICKER, &handle->eFlicker);
	cfg_getcfgbyenum(DBG_AE_EVCOMP_GRAD, &handle->u4EVCompGrad);
	cfg_getcfgbyenum(DBG_AE_EVCOMP, &handle->i4EVComp);

	cfg_getcfgbyenum(DBG_AE_CONV_RATIO_NUM, &handle->strConvRatio.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_CONV_RATIO_Y, handle->strConvRatio.i4Y);
	cfg_getcfgbyenum(DBG_AE_CONV_RATIO_X, handle->strConvRatio.i4X);
	cfg_getcfgbyenum(DBG_AE_CONV_INTO_STABLE_THD, &handle->u2ConvIntoStableThd);
	cfg_getcfgbyenum(DBG_AE_CONV_OUT_STABLE_THD, &handle->u2ConvOutStableThd);

	cfg_getcfgbyenum(DBG_AE_WIN_X_NUM, &handle->strAEStat.strWins[0].u4NumX);
	cfg_getcfgbyenum(DBG_AE_WIN_Y_NUM, &handle->strAEStat.strWins[0].u4NumY);

	cfg_getcfgbyenum(DBG_AE_EXPO_TBL_NUM, &strCFGPlainTbl.u4NumPoints);
	cfg_getcfgbyenum(DBG_AE_EXPO_TBL, strCFGPlainTbl.ExpoTbl);
	pthread_mutex_unlock(&handle->CmdMutex);

	pAE_SetPlainExpTbl(handle, &strCFGPlainTbl);

	pthread_mutex_lock(&handle->CmdMutex);

	cfg_getcfgbyenum(DBG_AE_WEIGHTING_TBL, handle->u4Wghts);
	if (handle->uDbgLevel) {
		pAE_ShowLUT("strConvRatio", handle->strConvRatio);
	}

	cfg_getcfgbyenum(DBG_AE_DR_BT_NUM, &handle->strSceneDR.strBrightPcentByLUT.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_DR_BT_PCENT_Y, handle->strSceneDR.strBrightPcentByLUT.i4Y);
	cfg_getcfgbyenum(DBG_AE_DR_BT_PCENT_X, handle->strSceneDR.strBrightPcentByLUT.i4X);
	cfg_getcfgbyenum(DBG_AE_DR_DT_NUM, &handle->strSceneDR.strDarkPcentByLUT.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_DR_DT_PCENT_Y, handle->strSceneDR.strDarkPcentByLUT.i4Y);
	cfg_getcfgbyenum(DBG_AE_DR_DT_PCENT_X, handle->strSceneDR.strDarkPcentByLUT.i4X);
	cfg_getcfgbyenum(DBG_AE_DR_BT_SORTY_WT, &handle->strSceneDR.u4BTSortBlockYWeighting);
	cfg_getcfgbyenum(DBG_AE_DR_DT_SORTY_WT, &handle->strSceneDR.u4DTSortBlockYWeighting);
	if (handle->uDbgLevel) {
		pAE_ShowLUT("strBrightPcentByLUT", handle->strSceneDR.strBrightPcentByLUT);
		pAE_ShowLUT("strDarkPcentByLUT", handle->strSceneDR.strDarkPcentByLUT);
	}

	cfg_getcfgbyenum(DBG_AE_STRATEGY, &handle->strStrategyParam.eStrategy);
	cfg_getcfgbyenum(DBG_AE_STRATEGY_WEIGHTING, &handle->strStrategyParam.u4Weighting);
	cfg_getcfgbyenum(DBG_AE_STRATEGY_UPPER_NUM, &handle->strStrategyParam.strUpperBound.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_STRATEGY_UPPER_Y, handle->strStrategyParam.strUpperBound.i4Y);
	cfg_getcfgbyenum(DBG_AE_STRATEGY_UPPER_X, handle->strStrategyParam.strUpperBound.i4X);
	cfg_getcfgbyenum(DBG_AE_STRATEGY_LOWER_NUM, &handle->strStrategyParam.strLowerBound.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_STRATEGY_LOWER_Y, handle->strStrategyParam.strLowerBound.i4Y);
	cfg_getcfgbyenum(DBG_AE_STRATEGY_LOWER_X, handle->strStrategyParam.strLowerBound.i4X);

	cfg_getcfgbyenum(DBG_AE_STGY_BT_PCENT_NUM, &handle->strStrategyBTDT.strBrightTone.strTotalPcentByLUT.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_STGY_BT_PCENT_Y, handle->strStrategyBTDT.strBrightTone.strTotalPcentByLUT.i4Y);
	cfg_getcfgbyenum(DBG_AE_STGY_BT_PCENT_X, handle->strStrategyBTDT.strBrightTone.strTotalPcentByLUT.i4X);
	cfg_getcfgbyenum(DBG_AE_STGY_BT_TARGET_NUM, &handle->strStrategyBTDT.strBrightTone.strTargetByLUT.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_STGY_BT_TARGET_Y, handle->strStrategyBTDT.strBrightTone.strTargetByLUT.i4Y);
	cfg_getcfgbyenum(DBG_AE_STGY_BT_TARGET_X, handle->strStrategyBTDT.strBrightTone.strTargetByLUT.i4X);

	cfg_getcfgbyenum(DBG_AE_ENABLE_STRETCH, &handle->strToneBalance.bEnable);

	cfg_getcfgbyenum(DBG_AE_MAIN_BT_PCENT_NUM, &handle->strToneBalance.strBrightTone.strTotalPcentByLUT.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_MAIN_BT_PCENT_Y, handle->strToneBalance.strBrightTone.strTotalPcentByLUT.i4Y);
	cfg_getcfgbyenum(DBG_AE_MAIN_BT_PCENT_X, handle->strToneBalance.strBrightTone.strTotalPcentByLUT.i4X);
	cfg_getcfgbyenum(DBG_AE_MAIN_BT_TARGET_NUM, &handle->strToneBalance.strBrightTone.strTargetByLUT.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_MAIN_BT_TARGET_Y, handle->strToneBalance.strBrightTone.strTargetByLUT.i4Y);
	cfg_getcfgbyenum(DBG_AE_MAIN_BT_TARGET_X, handle->strToneBalance.strBrightTone.strTargetByLUT.i4X);
	cfg_getcfgbyenum(DBG_AE_MAIN_BT_SORTY_WT, &handle->strToneBalance.u4BTBlockYWeighting);

	cfg_getcfgbyenum(DBG_AE_MAIN_BT_TARGETBYBV_NUM, &handle->strToneBalance.strBTTargetByBV.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_MAIN_BT_TARGETBYBV_Y, handle->strToneBalance.strBTTargetByBV.i4Y);
	cfg_getcfgbyenum(DBG_AE_MAIN_BT_TARGETBYBV_X, handle->strToneBalance.strBTTargetByBV.i4X);

	cfg_getcfgbyenum(DBG_AE_MAIN_BT_BLKYWGHT_NUM, &handle->strToneBalance.strBTBYWghtLUT.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_MAIN_BT_BLKYWGHT_Y, handle->strToneBalance.strBTBYWghtLUT.i4Y);
	cfg_getcfgbyenum(DBG_AE_MAIN_BT_BLKYWGHT_X, handle->strToneBalance.strBTBYWghtLUT.i4X);
	if (handle->uDbgLevel) {
		pAE_ShowLUT("strTotalPcentByLUT", handle->strToneBalance.strBrightTone.strTotalPcentByLUT);
		pAE_ShowLUT("strTargetByLUT", handle->strToneBalance.strBrightTone.strTargetByLUT);
		pAE_ShowLUT("strBTTargetByBV", handle->strToneBalance.strBTTargetByBV);
		pAE_ShowLUT("strBTBYWghtLUT", handle->strToneBalance.strBTBYWghtLUT);
	}

	cfg_getcfgbyenum(DBG_AE_MAIN_MT_PCENT_NUM, &handle->strToneBalance.strMidTone.strTotalPcentByLUT.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_MAIN_MT_PCENT_Y, handle->strToneBalance.strMidTone.strTotalPcentByLUT.i4Y);
	cfg_getcfgbyenum(DBG_AE_MAIN_MT_PCENT_X, handle->strToneBalance.strMidTone.strTotalPcentByLUT.i4X);
	cfg_getcfgbyenum(DBG_AE_MAIN_MT_TARGET_NUM, &handle->strToneBalance.strMidTone.strTargetByLUT.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_MAIN_MT_TARGET_Y, handle->strToneBalance.strMidTone.strTargetByLUT.i4Y);
	cfg_getcfgbyenum(DBG_AE_MAIN_MT_TARGET_X, handle->strToneBalance.strMidTone.strTargetByLUT.i4X);

	cfg_getcfgbyenum(DBG_AE_STGY_DT_PCENT_NUM, &handle->strStrategyBTDT.strDarkTone.strTotalPcentByLUT.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_STGY_DT_PCENT_Y, handle->strStrategyBTDT.strDarkTone.strTotalPcentByLUT.i4Y);
	cfg_getcfgbyenum(DBG_AE_STGY_DT_PCENT_X, handle->strStrategyBTDT.strDarkTone.strTotalPcentByLUT.i4X);
	cfg_getcfgbyenum(DBG_AE_STGY_DT_TARGET_NUM, &handle->strStrategyBTDT.strDarkTone.strTargetByLUT.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_STGY_DT_TARGET_Y, handle->strStrategyBTDT.strDarkTone.strTargetByLUT.i4Y);
	cfg_getcfgbyenum(DBG_AE_STGY_DT_TARGET_X, handle->strStrategyBTDT.strDarkTone.strTargetByLUT.i4X);

	cfg_getcfgbyenum(DBG_AE_MAIN_DT_PCENT_NUM, &handle->strToneBalance.strDarkTone.strTotalPcentByLUT.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_MAIN_DT_PCENT_Y, handle->strToneBalance.strDarkTone.strTotalPcentByLUT.i4Y);
	cfg_getcfgbyenum(DBG_AE_MAIN_DT_PCENT_X, handle->strToneBalance.strDarkTone.strTotalPcentByLUT.i4X);
	cfg_getcfgbyenum(DBG_AE_MAIN_DT_TARGET_NUM, &handle->strToneBalance.strDarkTone.strTargetByLUT.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_MAIN_DT_TARGET_Y, handle->strToneBalance.strDarkTone.strTargetByLUT.i4Y);
	cfg_getcfgbyenum(DBG_AE_MAIN_DT_TARGET_X, handle->strToneBalance.strDarkTone.strTargetByLUT.i4X);
	cfg_getcfgbyenum(DBG_AE_MAIN_DT_SORTY_WT, &handle->strToneBalance.u4DTBlockYWeighting);
	if (handle->uDbgLevel) {
		pAE_ShowLUT("strTotalPcentByLUT", handle->strToneBalance.strMidTone.strTotalPcentByLUT);
		pAE_ShowLUT("strTargetByLUT", handle->strToneBalance.strMidTone.strTargetByLUT);
		pAE_ShowLUT("strTotalPcentByLUT", handle->strToneBalance.strDarkTone.strTotalPcentByLUT);
		pAE_ShowLUT("strTargetByLUT", handle->strToneBalance.strDarkTone.strTargetByLUT);
	}

	cfg_getcfgbyenum(DBG_AE_ENABLE_BACKLIGHT, &handle->strFgBgBalance.bBackLightEnable);
	cfg_getcfgbyenum(DBG_AE_ENABLE_CENTEROVEREXP, &handle->strFgBgBalance.bCenterOverExpoEnable);
	cfg_getcfgbyenum(DBG_AE_FGWIN_RATIO, &handle->strFgBgBalance.u4FgWinRatio);
	cfg_getcfgbyenum(DBG_AE_FGBG_BL_HIST_PCENT, &handle->strFgBgBalance.u4BLHistPcent);
	cfg_getcfgbyenum(DBG_AE_FGBG_BL_HIST_WGHT, &handle->strFgBgBalance.u4BLHistWeighting);
	cfg_getcfgbyenum(DBG_AE_FGBG_COE_HIST_PCENT, &handle->strFgBgBalance.u4COEHistPcent);
	cfg_getcfgbyenum(DBG_AE_FGBG_COE_HIST_WGHT, &handle->strFgBgBalance.u4COEHistWeighting);
	cfg_getcfgbyenum(DBG_AE_FGBG_BACKLIGHT_NUM, &handle->strFgBgBalance.strBackLightProbLUT.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_FGBG_BACKLIGHT_PROB_Y, handle->strFgBgBalance.strBackLightProbLUT.i4Y);
	cfg_getcfgbyenum(DBG_AE_FGBG_BACKLIGHT_PROB_X, handle->strFgBgBalance.strBackLightProbLUT.i4X);
	cfg_getcfgbyenum(DBG_AE_FGBG_CENTEROVEREXP_NUM, &handle->strFgBgBalance.strCOEProbLUT.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_FGBG_CENTEROVEREXP_PROB_Y, handle->strFgBgBalance.strCOEProbLUT.i4Y);
	cfg_getcfgbyenum(DBG_AE_FGBG_CENTEROVEREXP_PROB_X, handle->strFgBgBalance.strCOEProbLUT.i4X);
	if (handle->uDbgLevel) {
		pAE_ShowLUT("strBackLightProbLUT", handle->strFgBgBalance.strBackLightProbLUT);
		pAE_ShowLUT("strCOEProbLUT", handle->strFgBgBalance.strCOEProbLUT);
	}

	cfg_getcfgbyenum(DBG_AE_ENABLE_WDR, &handle->strWDR.bEnable);
	cfg_getcfgbyenum(DBG_AE_WDR_BT_BLKPCENT_NUM, &handle->strWDR.strWDRRefBlkYPcentLUT.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_WDR_BT_BLKPCENT_Y, handle->strWDR.strWDRRefBlkYPcentLUT.i4Y);
	cfg_getcfgbyenum(DBG_AE_WDR_BT_BLKPCENT_X, handle->strWDR.strWDRRefBlkYPcentLUT.i4X);
	cfg_getcfgbyenum(DBG_AE_WDR_BT_BLKWGHT_NUM, &handle->strWDR.strWDRRefBlkYWghtLUT.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_WDR_BT_BLKWGHT_Y, handle->strWDR.strWDRRefBlkYWghtLUT.i4Y);
	cfg_getcfgbyenum(DBG_AE_WDR_BT_BLKWGHT_X, handle->strWDR.strWDRRefBlkYWghtLUT.i4X);
	cfg_getcfgbyenum(DBG_AE_WDR_BT_SKIPPCENT_NUM, &handle->strWDR.strWDRBTSkipPcent.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_WDR_BT_SKIPPCENT_Y, handle->strWDR.strWDRBTSkipPcent.i4Y);
	cfg_getcfgbyenum(DBG_AE_WDR_BT_SKIPPCENT_X, handle->strWDR.strWDRBTSkipPcent.i4X);
	cfg_getcfgbyenum(DBG_AE_WDR_BT_PCENT_NUM, &handle->strWDR.strWDRBrightTone.strTotalPcentByLUT.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_WDR_BT_PCENT_Y, handle->strWDR.strWDRBrightTone.strTotalPcentByLUT.i4Y);
	cfg_getcfgbyenum(DBG_AE_WDR_BT_PCENT_X, handle->strWDR.strWDRBrightTone.strTotalPcentByLUT.i4X);
	cfg_getcfgbyenum(DBG_AE_WDR_BT_TARGET_NUM, &handle->strWDR.strWDRBrightTone.strTargetByLUT.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_WDR_BT_TARGET_Y, handle->strWDR.strWDRBrightTone.strTargetByLUT.i4Y);
	cfg_getcfgbyenum(DBG_AE_WDR_BT_TARGET_X, handle->strWDR.strWDRBrightTone.strTargetByLUT.i4X);
	cfg_getcfgbyenum(DBG_AE_WDR_BT_DEFTARGET_NUM, &handle->strWDR.strWDRTarget.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_WDR_BT_DEFTARGET_Y, handle->strWDR.strWDRTarget.i4Y);
	cfg_getcfgbyenum(DBG_AE_WDR_BT_DEFTARGET_X, handle->strWDR.strWDRTarget.i4X);
	cfg_getcfgbyenum(DBG_AE_WDR_BT_UPPER_NUM, &handle->strWDR.strWDRBTUpper.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_WDR_BT_UPPER_Y, handle->strWDR.strWDRBTUpper.i4Y);
	cfg_getcfgbyenum(DBG_AE_WDR_BT_UPPER_X, handle->strWDR.strWDRBTUpper.i4X);
	cfg_getcfgbyenum(DBG_AE_WDR_BT_LOWER_NUM, &handle->strWDR.strWDRBTLower.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_WDR_BT_LOWER_Y, handle->strWDR.strWDRBTLower.i4Y);
	cfg_getcfgbyenum(DBG_AE_WDR_BT_LOWER_X, handle->strWDR.strWDRBTLower.i4X);
	cfg_getcfgbyenum(DBG_AE_WDR_DT_TARGET_NUM, &handle->strWDR.strWDRDTTarget.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_WDR_DT_TARGET_Y, handle->strWDR.strWDRDTTarget.i4Y);
	cfg_getcfgbyenum(DBG_AE_WDR_DT_TARGET_X, handle->strWDR.strWDRDTTarget.i4X);
	cfg_getcfgbyenum(DBG_AE_WDR_DT_UPPER_NUM, &handle->strWDR.strWDRDTUpper.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_WDR_DT_UPPER_Y, handle->strWDR.strWDRDTUpper.i4Y);
	cfg_getcfgbyenum(DBG_AE_WDR_DT_UPPER_X, handle->strWDR.strWDRDTUpper.i4X);
	cfg_getcfgbyenum(DBG_AE_WDR_DT_LOWER_NUM, &handle->strWDR.strWDRDTLower.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_WDR_DT_LOWER_Y, handle->strWDR.strWDRDTLower.i4Y);
	cfg_getcfgbyenum(DBG_AE_WDR_DT_LOWER_X, handle->strWDR.strWDRDTLower.i4X);
	cfg_getcfgbyenum(DBG_AE_WDR_MT_PCENT_NUM, &handle->strWDR.strWDRMTPcent.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_WDR_MT_PCENT_Y, handle->strWDR.strWDRMTPcent.i4Y);
	cfg_getcfgbyenum(DBG_AE_WDR_MT_PCENT_X, handle->strWDR.strWDRMTPcent.i4X);
	cfg_getcfgbyenum(DBG_AE_WDR_MT_TARGET_NUM, &handle->strWDR.strWDRMTTarget.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_WDR_MT_TARGET_Y, handle->strWDR.strWDRMTTarget.i4Y);
	cfg_getcfgbyenum(DBG_AE_WDR_MT_TARGET_X, handle->strWDR.strWDRMTTarget.i4X);
	cfg_getcfgbyenum(DBG_AE_WDR_BLENDOPT, &handle->strWDR.eBlendOpt);
	cfg_getcfgbyenum(DBG_AE_WDR_MAXDTRATIO, &handle->strWDR.u4MaxDTRatio);
	cfg_getcfgbyenum(DBG_AE_WDR_TARGETBYFIX_NUM, &handle->strWDR.strWDRTargetByFixRatio.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_WDR_TARGETBYFIX_Y, handle->strWDR.strWDRTargetByFixRatio.i4Y);
	cfg_getcfgbyenum(DBG_AE_WDR_TARGETBYFIX_X, handle->strWDR.strWDRTargetByFixRatio.i4X);
	cfg_getcfgbyenum(DBG_AE_WDR_TARGETBYFLAT_NUM, &handle->strWDR.strWDRTargetByFlatRatio.u2NumOfPoints);
	cfg_getcfgbyenum(DBG_AE_WDR_TARGETBYFLAT_Y, handle->strWDR.strWDRTargetByFlatRatio.i4Y);
	cfg_getcfgbyenum(DBG_AE_WDR_TARGETBYFLAT_X, handle->strWDR.strWDRTargetByFlatRatio.i4X);

	handle->bForceReCal = TRUE;
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAE_SetParamToCfg(cam_ae_handle_t *handle)
{
	u32 u4FNx10;

	handle->uDbgLevel = property_get_int("ae.debug.level", 0);
	if (handle->uDbgLevel & DBG_LIMIT) {
		AE_PRINT("-SKIP- \n");
		return 0;
	}

	pthread_mutex_lock(&handle->CmdMutex);
	cfg_setcfgbyenum(DBG_AE_CALI_AVOFFSET, &handle->strCaliData.i4AVOffset);
	cfg_setcfgbyenum(DBG_AE_CALI_BVOFFSET, &handle->strCaliData.i4BVOffset);
	cfg_setcfgbyenum(DBG_AE_CALI_ISO100GAIN, &handle->strCaliData.u4ISO100Gain);
	cfg_setcfgbyenum(DBG_AE_CALI_MINISO, &handle->strCaliData.u4MinISO);

	cfg_setcfgbyenum(DBG_AE_INIT_SHUTTER, &handle->u4InitShutter);
	cfg_setcfgbyenum(DBG_AE_INIT_GAIN, &handle->u4InitGain);
	cfg_setcfgbyenum(DBG_AE_INIT_FNUM, &handle->u4InitFNum);
	handle->u4ISO = (SV2GAIN(handle->strCurExpo.i4SSVxBASE + handle->strCurExpo.i4DSVxBASE) * 100 +
			 handle->strCaliData.u4ISO100Gain / 2) / handle->strCaliData.u4ISO100Gain;

	cfg_setcfgbyenum(DBG_AE_ISO, &handle->u4ISO);

	cfg_setcfgbyenum(DBG_AE_LVX10, &handle->u4CurLVx10);
	u4FNx10 = AV2FN(handle->strCurExpo.i4AVxBASE);

	cfg_setcfgbyenum(DBG_AE_AV, &u4FNx10);
	cfg_setcfgbyenum(DBG_AE_TV, &handle->strExpoVal.u4SensorUSec);
	cfg_setcfgbyenum(DBG_AE_BV, &handle->strCurExpo.i4BVxBASE);
	cfg_setcfgbyenum(DBG_AE_ASV, &handle->strExpoVal.u4SensorGain);
	cfg_setcfgbyenum(DBG_AE_DSV, &handle->strExpoVal.u4ISPGain);

	cfg_setcfgbyenum(DBG_AE_CUR_AVGY, &handle->u4AvgY);

	cfg_setcfgbyenum(DBG_AE_CUR_WY, &handle->u4CurY);

	cfg_setcfgbyenum(DBG_AE_IS_STABLE, &handle->bStable);

	cfg_setcfgbyenum(DBG_AE_DEFAULT_TARGET, &handle->u4Target);
	cfg_setcfgbyenum(DBG_AE_TARGET_LUT_NUM, &handle->strTargetLut.u2NumOfPoints);
	cfg_setcfgbyenum(DBG_AE_TARGET_LUT_Y, handle->strTargetLut.i4Y);
	cfg_setcfgbyenum(DBG_AE_TARGET_LUT_X, handle->strTargetLut.i4X);

	cfg_setcfgbyenum(DBG_AE_FPS_CTRL, &handle->eFPSCtrl);
	cfg_setcfgbyenum(DBG_AE_SHUTTER_COMP_GAIN, &handle->eShutterCompGain);
	cfg_setcfgbyenum(DBG_AE_SCENE_MODE, &handle->eSceneMode);
	cfg_setcfgbyenum(DBG_AE_SCENE, &handle->eScene);

	cfg_setcfgbyenum(DBG_AE_FLICKER_MODE, &handle->eFlickerMode);
	cfg_setcfgbyenum(DBG_AE_FLICKER, &handle->eFlicker);
	cfg_setcfgbyenum(DBG_AE_EVCOMP_GRAD, &handle->u4EVCompGrad);
	cfg_setcfgbyenum(DBG_AE_EVCOMP, &handle->i4EVComp);
	cfg_setcfgbyenum(DBG_AE_CONV_RATIO_NUM, &handle->strConvRatio.u2NumOfPoints);
	cfg_setcfgbyenum(DBG_AE_CONV_RATIO_Y, handle->strConvRatio.i4Y);
	cfg_setcfgbyenum(DBG_AE_CONV_RATIO_X, handle->strConvRatio.i4X);
	cfg_setcfgbyenum(DBG_AE_CONV_INTO_STABLE_THD, &handle->u2ConvIntoStableThd);
	cfg_setcfgbyenum(DBG_AE_CONV_OUT_STABLE_THD, &handle->u2ConvOutStableThd);
	cfg_setcfgbyenum(DBG_AE_WIN_X_NUM, &handle->strAEStat.strWins[0].u4NumX);
	cfg_setcfgbyenum(DBG_AE_WIN_Y_NUM, &handle->strAEStat.strWins[0].u4NumY);
	cfg_setcfgbyenum(DBG_AE_EXPO_TBL_NUM, &handle->strPlainExpoTbl.u4NumPoints);
	cfg_setcfgbyenum(DBG_AE_EXPO_TBL, handle->strPlainExpoTbl.ExpoTbl);
	cfg_setcfgbyenum(DBG_AE_METERING_TYPE, &handle->strAEStat.eWinWght);
	cfg_setcfgbyenum(DBG_AE_WEIGHTING_TBL, handle->u4Wghts);

	cfg_setcfgbyenum(DBG_AE_DR_BT_NUM, &handle->strSceneDR.strBrightPcentByLUT.u2NumOfPoints);
	cfg_setcfgbyenum(DBG_AE_DR_BT_PCENT_Y, handle->strSceneDR.strBrightPcentByLUT.i4Y);
	cfg_setcfgbyenum(DBG_AE_DR_BT_PCENT_X, handle->strSceneDR.strBrightPcentByLUT.i4X);
	cfg_setcfgbyenum(DBG_AE_DR_DT_NUM, &handle->strSceneDR.strDarkPcentByLUT.u2NumOfPoints);
	cfg_setcfgbyenum(DBG_AE_DR_DT_PCENT_Y, handle->strSceneDR.strDarkPcentByLUT.i4Y);
	cfg_setcfgbyenum(DBG_AE_DR_DT_PCENT_X, handle->strSceneDR.strDarkPcentByLUT.i4X);
	cfg_setcfgbyenum(DBG_AE_DR_BT_SORTY_WT, &handle->strSceneDR.u4BTSortBlockYWeighting);
	cfg_setcfgbyenum(DBG_AE_DR_DT_SORTY_WT, &handle->strSceneDR.u4DTSortBlockYWeighting);
	cfg_setcfgbyenum(DBG_AE_DR_BT_FINAL_PCENT, &handle->strSceneDR.u4StsBrightPcent);
	cfg_setcfgbyenum(DBG_AE_DR_DT_FINAL_PCENT, &handle->strSceneDR.u4StsDarkPcent);
	cfg_setcfgbyenum(DBG_AE_DR_BT_Y, &handle->strSceneDR.u4StsBTY);
	cfg_setcfgbyenum(DBG_AE_DR_DT_Y, &handle->strSceneDR.u4StsDTY);
	cfg_setcfgbyenum(DBG_AE_DR_BT_BLOCK_Y, &handle->strSceneDR.u4StsBTBlockY);
	cfg_setcfgbyenum(DBG_AE_DR_DT_BLOCK_Y, &handle->strSceneDR.u4StsDTBlockY);
	cfg_setcfgbyenum(DBG_AE_DR, &handle->strSceneDR.u4DR);

	cfg_setcfgbyenum(DBG_AE_STRATEGY, &handle->strStrategyParam.eStrategy);
	cfg_setcfgbyenum(DBG_AE_STRATEGY_WEIGHTING, &handle->strStrategyParam.u4Weighting);
	cfg_setcfgbyenum(DBG_AE_STRATEGY_UPPER_NUM, &handle->strStrategyParam.strUpperBound.u2NumOfPoints);
	cfg_setcfgbyenum(DBG_AE_STRATEGY_UPPER_Y, handle->strStrategyParam.strUpperBound.i4Y);
	cfg_setcfgbyenum(DBG_AE_STRATEGY_UPPER_X, handle->strStrategyParam.strUpperBound.i4X);
	cfg_setcfgbyenum(DBG_AE_STRATEGY_LOWER_NUM, &handle->strStrategyParam.strLowerBound.u2NumOfPoints);
	cfg_setcfgbyenum(DBG_AE_STRATEGY_LOWER_Y, handle->strStrategyParam.strLowerBound.i4Y);
	cfg_setcfgbyenum(DBG_AE_STRATEGY_LOWER_X, handle->strStrategyParam.strLowerBound.i4X);

	cfg_setcfgbyenum(DBG_AE_ENABLE_STRETCH, &handle->strToneBalance.bEnable);

	cfg_setcfgbyenum(DBG_AE_STGY_BT_STS_PCENT, &handle->strStrategyBTDT.strBrightTone.u4StsPcent);
	cfg_setcfgbyenum(DBG_AE_STGY_BT_STS_TARGET, &handle->strStrategyBTDT.strBrightTone.u4StsTarget);
	cfg_setcfgbyenum(DBG_AE_STGY_BT_STS_FINALTARGET, &handle->strStrategyBTDT.u4BTFinalTarget);

	cfg_setcfgbyenum(DBG_AE_MAIN_BT_PCENT_NUM, &handle->strToneBalance.strBrightTone.strTotalPcentByLUT.u2NumOfPoints);
	cfg_setcfgbyenum(DBG_AE_MAIN_BT_PCENT_Y, handle->strToneBalance.strBrightTone.strTotalPcentByLUT.i4Y);
	cfg_setcfgbyenum(DBG_AE_MAIN_BT_PCENT_X, handle->strToneBalance.strBrightTone.strTotalPcentByLUT.i4X);

	cfg_setcfgbyenum(DBG_AE_MAIN_BT_TARGET_NUM, &handle->strToneBalance.strBrightTone.strTargetByLUT.u2NumOfPoints);
	cfg_setcfgbyenum(DBG_AE_MAIN_BT_TARGET_Y, handle->strToneBalance.strBrightTone.strTargetByLUT.i4Y);
	cfg_setcfgbyenum(DBG_AE_MAIN_BT_TARGET_X, handle->strToneBalance.strBrightTone.strTargetByLUT.i4X);

	cfg_setcfgbyenum(DBG_AE_MAIN_BT_TARGETBYBV_NUM, &handle->strToneBalance.strBTTargetByBV.u2NumOfPoints);
	cfg_setcfgbyenum(DBG_AE_MAIN_BT_TARGETBYBV_Y, handle->strToneBalance.strBTTargetByBV.i4Y);
	cfg_setcfgbyenum(DBG_AE_MAIN_BT_TARGETBYBV_X, handle->strToneBalance.strBTTargetByBV.i4X);

	cfg_setcfgbyenum(DBG_AE_MAIN_BT_BLKYWGHT_NUM, &handle->strToneBalance.strBTBYWghtLUT.u2NumOfPoints);
	cfg_setcfgbyenum(DBG_AE_MAIN_BT_BLKYWGHT_Y, handle->strToneBalance.strBTBYWghtLUT.i4Y);
	cfg_setcfgbyenum(DBG_AE_MAIN_BT_BLKYWGHT_X, handle->strToneBalance.strBTBYWghtLUT.i4X);

	cfg_setcfgbyenum(DBG_AE_MAIN_BT_SORTY_WT, &handle->strToneBalance.u4BTBlockYWeighting);
	cfg_setcfgbyenum(DBG_AE_MAIN_BT_FINAL_PCENT, &handle->strToneBalance.strBrightTone.u4StsPcent);
	cfg_setcfgbyenum(DBG_AE_MAIN_BT_FINAL_TARGET, &handle->strToneBalance.strBrightTone.u4StsTarget);
	cfg_setcfgbyenum(DBG_AE_MAIN_BT_BLOCK_Y, &handle->strToneBalance.u4StsBTBlockY);
	cfg_setcfgbyenum(DBG_AE_MAIN_BT_Y, &handle->strToneBalance.strBrightTone.u4CurY);
	cfg_setcfgbyenum(DBG_AE_MAIN_BT_TARGET, &handle->strToneBalance.u4StsBTTarget);

	cfg_setcfgbyenum(DBG_AE_MAIN_MT_PCENT_NUM, &handle->strToneBalance.strMidTone.strTotalPcentByLUT.u2NumOfPoints);
	cfg_setcfgbyenum(DBG_AE_MAIN_MT_PCENT_Y, handle->strToneBalance.strMidTone.strTotalPcentByLUT.i4Y);
	cfg_setcfgbyenum(DBG_AE_MAIN_MT_PCENT_X, handle->strToneBalance.strMidTone.strTotalPcentByLUT.i4X);
	cfg_setcfgbyenum(DBG_AE_MAIN_MT_TARGET_NUM, &handle->strToneBalance.strMidTone.strTargetByLUT.u2NumOfPoints);
	cfg_setcfgbyenum(DBG_AE_MAIN_MT_TARGET_Y, handle->strToneBalance.strMidTone.strTargetByLUT.i4Y);
	cfg_setcfgbyenum(DBG_AE_MAIN_MT_TARGET_X, handle->strToneBalance.strMidTone.strTargetByLUT.i4X);
	cfg_setcfgbyenum(DBG_AE_MAIN_MT_FINAL_PCENT, &handle->strToneBalance.strMidTone.u4StsPcent);
	cfg_setcfgbyenum(DBG_AE_MAIN_MT_FINAL_TARGET, &handle->strToneBalance.strMidTone.u4StsTarget);
	cfg_setcfgbyenum(DBG_AE_MAIN_MT_Y, &handle->strToneBalance.strMidTone.u4CurY);
	cfg_setcfgbyenum(DBG_AE_MAIN_MT_TARGET, &handle->strToneBalance.u4StsMTTarget);

	cfg_setcfgbyenum(DBG_AE_STGY_DT_STS_PCENT, &handle->strStrategyBTDT.strDarkTone.u4StsPcent);
	cfg_setcfgbyenum(DBG_AE_STGY_DT_STS_TARGET, &handle->strStrategyBTDT.strDarkTone.u4StsTarget);
	cfg_setcfgbyenum(DBG_AE_STGY_DT_STS_FINALTARGET, &handle->strStrategyBTDT.u4DTFinalTarget);

	cfg_setcfgbyenum(DBG_AE_MAIN_DT_PCENT_NUM, &handle->strToneBalance.strDarkTone.strTotalPcentByLUT.u2NumOfPoints);
	cfg_setcfgbyenum(DBG_AE_MAIN_DT_PCENT_Y, handle->strToneBalance.strDarkTone.strTotalPcentByLUT.i4Y);
	cfg_setcfgbyenum(DBG_AE_MAIN_DT_PCENT_X, handle->strToneBalance.strDarkTone.strTotalPcentByLUT.i4X);
	cfg_setcfgbyenum(DBG_AE_MAIN_DT_TARGET_NUM, &handle->strToneBalance.strDarkTone.strTargetByLUT.u2NumOfPoints);
	cfg_setcfgbyenum(DBG_AE_MAIN_DT_TARGET_Y, handle->strToneBalance.strDarkTone.strTargetByLUT.i4Y);
	cfg_setcfgbyenum(DBG_AE_MAIN_DT_TARGET_X, handle->strToneBalance.strDarkTone.strTargetByLUT.i4X);
	cfg_setcfgbyenum(DBG_AE_MAIN_DT_SORTY_WT, &handle->strToneBalance.u4DTBlockYWeighting);
	cfg_setcfgbyenum(DBG_AE_MAIN_DT_FINAL_PCENT, &handle->strToneBalance.strDarkTone.u4StsPcent);
	cfg_setcfgbyenum(DBG_AE_MAIN_DT_FINAL_TARGET, &handle->strToneBalance.strDarkTone.u4StsTarget);
	cfg_setcfgbyenum(DBG_AE_MAIN_DT_BLOCK_Y, &handle->strToneBalance.u4StsDTBlockY);
	cfg_setcfgbyenum(DBG_AE_MAIN_DT_Y, &handle->strToneBalance.strDarkTone.u4CurY);
	cfg_setcfgbyenum(DBG_AE_MAIN_DT_TARGET, &handle->strToneBalance.u4StsDTTarget);

	cfg_setcfgbyenum(DBG_AE_MAIN_FINAL_TARGET, &handle->strToneBalance.u4StsFinalTarget);

	cfg_setcfgbyenum(DBG_AE_ENABLE_BACKLIGHT, &handle->strFgBgBalance.bBackLightEnable);
	cfg_setcfgbyenum(DBG_AE_ENABLE_CENTEROVEREXP, &handle->strFgBgBalance.bCenterOverExpoEnable);
	cfg_setcfgbyenum(DBG_AE_FGWIN_RATIO, &handle->strFgBgBalance.u4FgWinRatio);
	cfg_setcfgbyenum(DBG_AE_FGBG_BL_HIST_PCENT, &handle->strFgBgBalance.u4BLHistPcent);
	cfg_setcfgbyenum(DBG_AE_FGBG_BL_HIST_WGHT, &handle->strFgBgBalance.u4BLHistWeighting);
	cfg_setcfgbyenum(DBG_AE_FGBG_COE_HIST_PCENT, &handle->strFgBgBalance.u4COEHistPcent);
	cfg_setcfgbyenum(DBG_AE_FGBG_COE_HIST_WGHT, &handle->strFgBgBalance.u4COEHistWeighting);
	cfg_setcfgbyenum(DBG_AE_FGBG_BACKLIGHT_NUM, &handle->strFgBgBalance.strBackLightProbLUT.u2NumOfPoints);
	cfg_setcfgbyenum(DBG_AE_FGBG_BACKLIGHT_PROB_Y, handle->strFgBgBalance.strBackLightProbLUT.i4Y);
	cfg_setcfgbyenum(DBG_AE_FGBG_BACKLIGHT_PROB_X, handle->strFgBgBalance.strBackLightProbLUT.i4X);
	cfg_setcfgbyenum(DBG_AE_FGBG_CENTEROVEREXP_NUM, &handle->strFgBgBalance.strCOEProbLUT.u2NumOfPoints);
	cfg_setcfgbyenum(DBG_AE_FGBG_CENTEROVEREXP_PROB_Y, handle->strFgBgBalance.strCOEProbLUT.i4Y);
	cfg_setcfgbyenum(DBG_AE_FGBG_CENTEROVEREXP_PROB_X, handle->strFgBgBalance.strCOEProbLUT.i4X);
	cfg_setcfgbyenum(DBG_AE_FGBG_BACKLIGHT_FINAL_PROB, &handle->strFgBgBalance.u4StsBackLightFinalProb);
	cfg_setcfgbyenum(DBG_AE_FGBG_CENTEROVEREXP_FINAL_PROB, &handle->strFgBgBalance.u4StsCOEProb);
	cfg_setcfgbyenum(DBG_AE_FGBG_BL_DIFF, &handle->strFgBgBalance.u4StsMaxBLRatio);
	cfg_setcfgbyenum(DBG_AE_FGBG_COE_DIFF, &handle->strFgBgBalance.strCOE.u4FgBgRatio);
	cfg_setcfgbyenum(DBG_AE_FGBG_BL_HISTY, &handle->strFgBgBalance.u4StsBLHistY);
	cfg_setcfgbyenum(DBG_AE_FGBG_COE_HISTY, &handle->strFgBgBalance.u4StsCOEHistY);
	cfg_setcfgbyenum(DBG_AE_FGBG_BL_BLKY, &handle->strFgBgBalance.u4StsBLBlockY);
	cfg_setcfgbyenum(DBG_AE_FGBG_COE_BLKY, &handle->strFgBgBalance.u4StsCOEBlockY);

	cfg_setcfgbyenum(DBG_AE_FGBG_BL_FGY, &handle->strFgBgBalance.strBL[handle->strFgBgBalance.u4StsMaxBLIdx].u4FgY);
	cfg_setcfgbyenum(DBG_AE_FGBG_COE_FGY, &handle->strFgBgBalance.strCOE.u4FgY);
	cfg_setcfgbyenum(DBG_AE_FGBG_BL_BGY, &handle->strFgBgBalance.strBL[handle->strFgBgBalance.u4StsMaxBLIdx].u4BgY);
	cfg_setcfgbyenum(DBG_AE_FGBG_COE_BGY, &handle->strFgBgBalance.strCOE.u4BgY);

	cfg_setcfgbyenum(DBG_AE_FGBG_BL_TARGET, &handle->strFgBgBalance.u4StsBLTarget);
	cfg_setcfgbyenum(DBG_AE_FGBG_COE_TARGET, &handle->strFgBgBalance.u4StsCOETarget);
	cfg_setcfgbyenum(DBG_AE_FINAL_SCENE_TARGET, &handle->u4SceneTarget);

	cfg_setcfgbyenum(DBG_AE_HIST_STS, handle->strAEStat.u4Hist[1]);
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

/* The point that a plain (F number, time, gains) table row stands for. */
static s32 pAE_ConvExpoTbl(AE_APEX_EXPOTBL *pApexTbl, AE_EXPO_TBL *pCusTbl)
{
	u32 i;

	if (!pApexTbl || !pCusTbl || pCusTbl->u4NumPoints == 0) {
		AE_ERR("NULL pointer: Apex:0x%08x, Cus:0x%08x, u4NumPoints:%d\n", (int)pApexTbl, (int)pCusTbl,
		       pCusTbl ? (int)pCusTbl->u4NumPoints : 0);
		return -1;
	}

	pApexTbl->u4NumPoints = pCusTbl->u4NumPoints;
	for (i = 0; i < pCusTbl->u4NumPoints; i++) {
		pApexTbl->Points[i].i4AVxBASE = FN2AV(pCusTbl->ExpoTbl[i].u4FNumx10);
		pApexTbl->Points[i].i4TVxBASE = US2TV(pCusTbl->ExpoTbl[i].u4USec);
		pApexTbl->Points[i].i4SSVxBASE = GAIN2SV(pCusTbl->ExpoTbl[i].u4SensorGain);
		pApexTbl->Points[i].i4DSVxBASE = GAIN2SV(pCusTbl->ExpoTbl[i].u4TotalGain) - pApexTbl->Points[i].i4SSVxBASE;
		pApexTbl->Points[i].i4BVxBASE = pApexTbl->Points[i].i4AVxBASE + pApexTbl->Points[i].i4TVxBASE -
						(pApexTbl->Points[i].i4SSVxBASE + pApexTbl->Points[i].i4DSVxBASE);
	}
	pApexTbl->MinBV = pApexTbl->Points[pApexTbl->u4NumPoints - 1];
	pApexTbl->MaxBV = pApexTbl->Points[0];
	return 0;
}

static inline int pAE_InitSensorParameters(cam_ae_handle_t *handle)
{
	CUS_SHUTTER_INFO info;

	handle->strExpoVal.uUsecDelayCnt = handle->sensor->sen_cfg.ae_shutter_delay;
	handle->strExpoVal.uAGainDelayCnt = handle->sensor->sen_cfg.ae_gain_delay;
	handle->strExpoVal.uDGainDelayCnt = 1;
	handle->strExpoVal.uMaxDelayCnt = MAX(handle->strExpoVal.uUsecDelayCnt, handle->strExpoVal.uAGainDelayCnt);
	handle->sensor->sen_ctl.sen_GetAEMinMaxGain(handle->sensor, &handle->strExpoVal.u4HWSensorMinGain,
						    &handle->strExpoVal.u4HWSensorMaxGain);
	handle->sensor->sen_ctl.sen_GetShutterInfo(handle->sensor, &info);
	handle->strExpoVal.u4HWSensorMinUS = (info.min + 500) / 1000;
	handle->strExpoVal.u4HWSensorMaxUS = (info.max + 500) / 1000;
	handle->strExpoVal.u4HWSensorShutterStepNS = info.step;
	AE_DBG(DBG_SENSOR, "[%s]-------------HW:%d/%d/%d/%d---------\n", __FUNCTION__,
	       handle->strExpoVal.u4HWSensorMinGain, handle->strExpoVal.u4HWSensorMaxGain,
	       handle->strExpoVal.u4HWSensorMinUS, handle->strExpoVal.u4HWSensorMaxUS);
	return 0;
}

/* Moves a part of the digital gain to the feedback of the IR pixels. */
static inline u32 pAE_ShareIRFeedBack(cam_ae_handle_t *handle, u32 dgain)
{
	u32 u4Gain = dgain * 10000;

	dgain = u4Gain / handle->u2IRFeedBakckRatio;
	if (dgain > handle->strExpoVal.u4HWISPMaxGain) {
		handle->u2IRFeedBakckRatio = u4Gain / handle->strExpoVal.u4HWISPMaxGain;
		dgain = handle->strExpoVal.u4HWISPMaxGain;
	} else if (dgain < handle->strExpoVal.u4MinISPGain) {
		handle->u2IRFeedBakckRatio = u4Gain / handle->strExpoVal.u4MinISPGain;
		dgain = handle->strExpoVal.u4MinISPGain;
	}
	return dgain;
}

/*
 * Turns the exposure into sensor and ISP values, to be set by the frame
 * callbacks. Fails when the next frame has begun meanwhile.
 */
static inline int pAE_SetExposure(cam_ae_handle_t *handle, AE_APEX_EXPO expo)
{
	AE_EXPOVAL strExpoVal = handle->strExpoVal;
	u32 u4SensorShutterStepNS = MAX(handle->strExpoVal.u4HWSensorShutterStepNS, 1);
	u32 u4TmpUSec = TV2US(expo.i4TVxBASE);
	u32 u4TempTotalGain = SV2GAIN(expo.i4SSVxBASE + expo.i4DSVxBASE);
	u32 u4SensorUSec = MAX(u4SensorShutterStepNS * (u4TmpUSec * 1000 / u4SensorShutterStepNS) / 1000, 1);
	u32 u4StepGain = ((u4TmpUSec << 10) + (u4SensorUSec >> 1)) / u4SensorUSec;
	u32 u4TotalGain = (u4TempTotalGain * u4StepGain + 512) >> 10;
	u32 u4Fnx10 = AV2FN(expo.i4AVxBASE);
	u32 u4SensorGain, u4ISPGain;
	u32 FCnt;
	int switch_test;

	/* Stays, even if the total gain is set back below. */
	strExpoVal.u4PrevTotalGain = handle->strExpoVal.u4TotalGain;
	strExpoVal.u4TotalGain = u4TotalGain;
	if (handle->eShutterCompGain == COMP_BY_SENSOR_GAIN) {
		u4ISPGain = SV2GAIN(expo.i4DSVxBASE);
		u4SensorGain = ((u4TotalGain << 10) + (u4ISPGain >> 1)) / MAX(u4ISPGain, 1024);
	} else {
		u4SensorGain = SV2GAIN(expo.i4SSVxBASE);
		u4ISPGain = ((u4TotalGain << 10) + (u4SensorGain >> 1)) / MAX(u4SensorGain, 1024);
	}
	if (handle->isp->isp_drv->isp8_cfg->reg_hist_ir_en)
		u4ISPGain = pAE_ShareIRFeedBack(handle, u4ISPGain);

	if (u4ISPGain > handle->strExpoVal.u4HWISPMaxGain || u4ISPGain < 1024) {
		AE_DBG(DBG_EXPO, "[%s] DGain(>16x or <1x): dgain:%d, again:%d, StepNS:%d, u4TmpUSec:%d, usec:%d, u4TempTotalGain:%d, totalgain:%d, StepGain:%d\n",
		       __FUNCTION__, u4ISPGain, u4SensorGain, u4SensorShutterStepNS, u4TmpUSec, u4SensorUSec,
		       u4TempTotalGain, u4TotalGain, u4StepGain);
		u4ISPGain = ((u4TempTotalGain << 10) + (u4SensorGain >> 1)) / MAX(u4SensorGain, 1024);
		u4ISPGain = u4ISPGain < 1024 ? 1024 : MIN(u4ISPGain, handle->strExpoVal.u4HWISPMaxGain);
		if (handle->isp->isp_drv->isp8_cfg->reg_hist_ir_en)
			u4ISPGain = pAE_ShareIRFeedBack(handle, u4ISPGain);
		u4TotalGain = u4TempTotalGain;
		u4SensorUSec = u4TmpUSec;
	}
	if (u4SensorGain > handle->strExpoVal.u4MaxSensorGain || u4SensorGain < handle->strExpoVal.u4MinSensorGain) {
		AE_DBG(DBG_EXPO, "[%s] AGain(>Max or <Min):dgain: %d, again:%d, StepNS:%d, u4TmpUSec:%d, usec:%d, u4TempTotalGain:%d, totalgain:%d, StepGain:%d\n",
		       __FUNCTION__, u4ISPGain, u4SensorGain, u4SensorShutterStepNS, u4TmpUSec, u4SensorUSec,
		       u4TempTotalGain, u4TotalGain, u4StepGain);
		u4SensorGain = u4SensorGain < handle->strExpoVal.u4MinSensorGain ? handle->strExpoVal.u4MinSensorGain :
			       MIN(u4SensorGain, handle->strExpoVal.u4MaxSensorGain);
	}

	if (handle->SyncFrameCnt != handle->isp->FrameState->u4FrameCnt) {
		AE_DBG(DBG_EXPO, "[%s] Cannot complete AE before VSyncEnd!\n", __FUNCTION__);
		AE_DBG(DBG_EXPO, "[%s] Not Sync! bInActive:%d, SyncCnt:%d, FramCnt %d\n", __FUNCTION__,
		       handle->isp->FrameState->bActive, handle->SyncFrameCnt, handle->isp->FrameState->u4FrameCnt);
		return -1;
	}

	FCnt = handle->isp->FrameState->u4FrameCnt;
	strExpoVal.gain_delay = handle->strExpoVal.uMaxDelayCnt + FCnt - handle->strExpoVal.uAGainDelayCnt + 1;
	strExpoVal.dgain_delay = handle->strExpoVal.uMaxDelayCnt + FCnt - handle->strExpoVal.uDGainDelayCnt + 1;
	strExpoVal.usec_delay = handle->strExpoVal.uMaxDelayCnt + FCnt - handle->strExpoVal.uUsecDelayCnt + 1;

	switch_test = property_get_int("ae.debug.switch_test", 0);
	if (handle->uDbgLevel == 0 || switch_test == 0) {
		strExpoVal.u4PrevSensorGain = handle->strExpoVal.u4SensorGain;
		strExpoVal.u4PrevISPGain = handle->strExpoVal.u4ISPGain;
		strExpoVal.u4PrevSensorUSec = handle->strExpoVal.u4SensorUSec;
		strExpoVal.u4SensorGain = u4SensorGain;
		strExpoVal.u4ISPGain = u4ISPGain;
		strExpoVal.u4SensorUSec = u4SensorUSec;
		strExpoVal.u4PrevFnx10 = handle->strExpoVal.u4Fnx10;
		strExpoVal.u4Fnx10 = u4Fnx10;
		handle->u2IRFeedBakckRatioPre = handle->u2IRFeedBakckRatio;
		if (handle->isp->isp_drv->isp8_cfg->reg_hist_ir_en)
			strExpoVal.u4TotalGain = (u4ISPGain * u4SensorGain) >> 10;
	}
	strExpoVal.u4ShutterStepGain = u4StepGain;
	strExpoVal.bAGainDone = FALSE;
	strExpoVal.bDGainDone = FALSE;
	strExpoVal.bUSecDone = FALSE;
	strExpoVal.bApertureDone = FALSE;
	AE_DBG(DBG_SENSOR, "[%s] FCnt/Sync:%d,%d bInActive:%d, CurY/SceneTarget: %d/%d, FPS:%d, BSGain:%d, u4TempTotalGain:%d, u4ShutterStepGain:%d, USec/AGain/DGain: %d,%d,%d\n",
	       __FUNCTION__, FCnt, handle->SyncFrameCnt, handle->isp->FrameState->bActive, handle->u4CurY,
	       handle->u4SceneTarget, handle->u4CurFPS, handle->u4BandingGain, u4TempTotalGain,
	       u4StepGain, u4SensorUSec, u4SensorGain, u4ISPGain);

	if (handle->SyncFrameCnt != handle->isp->FrameState->u4FrameCnt) {
		AE_DBG(DBG_EXPO, "[%s] Not Sync, bInActive:%d, SyncCnt:%d, FramCnt %d\n", __FUNCTION__,
		       handle->isp->FrameState->bActive, handle->SyncFrameCnt, handle->isp->FrameState->u4FrameCnt);
		return -1;
	}
	handle->strExpoVal = strExpoVal;
	return 0;
}

/* True when the brightness has left the stable range for long enough. */
static inline bool pAE_CheckAEAS(cam_ae_handle_t *handle)
{
	u32 u4Thd, u4CountThd;

	if (handle->strAEAS.bEnable == FALSE)
		return TRUE;
	if (handle->u4CurY >= handle->strAEAS.u4StableY) {
		u4Thd = handle->strAEAS.u4BrightYDiffThd;
		u4CountThd = handle->strAEAS.u4UnStableBrightCountThd;
	} else {
		u4Thd = handle->strAEAS.u4DarkYDiffThd;
		u4CountThd = handle->strAEAS.u4UnStableDarkCountThd;
	}
	if (handle->bForceReCal == TRUE || ABS((s32)(handle->u4CurY - handle->strAEAS.u4StableY)) >= u4Thd) {
		handle->strAEAS.u4UnStableCount = MAX(handle->strAEAS.u4UnStableDarkCountThd,
						      handle->strAEAS.u4UnStableBrightCountThd) + 1;
		return TRUE;
	}
	if (handle->strAEAS.u4UnStableCount > u4CountThd)
		return TRUE;
	handle->strAEAS.u4UnStableCount++;
	return FALSE;
}

/* How far the brightness has moved from what the last exposure step should give. */
static inline void pAE_CheckLinearity(cam_ae_handle_t *handle)
{
	s32 i4PreBV = handle->strPreExpo.i4TVxBASE + handle->strPreExpo.i4AVxBASE -
		      (handle->strPreExpo.i4SSVxBASE + handle->strPreExpo.i4DSVxBASE);
	s32 i4CurBV = handle->strCurExpo.i4TVxBASE + handle->strCurExpo.i4AVxBASE -
		      (handle->strCurExpo.i4SSVxBASE + handle->strCurExpo.i4DSVxBASE);
	s32 i4DeltaEV = i4PreBV - i4CurBV;
	s32 i4YDeltaEV = Log2LumxBASE[handle->u4CurY] - Log2LumxBASE[handle->u4PreY];
	u32 u4Diff = ABS(i4YDeltaEV - i4DeltaEV);

	if (u4Diff)
		AE_DBG(DBG_SENSOR, "[%s:%d] %d, Non-linear (PreBV/CurBV):%d,%d, (u4PreY/u4PredY/u4CurY)/(SmoothEV/i4DeltaEV/i4YDeltaEV): (%d,%d,%d), (%d,%d,%d)\n",
		       __FUNCTION__, handle->isp->FrameState->u4FrameCnt, u4Diff, (int)i4PreBV, (int)i4CurBV,
		       handle->u4PreY, handle->u4PredY, handle->u4CurY, (int)handle->i4DeltaEV, (int)i4DeltaEV,
		       (int)i4YDeltaEV);
	handle->u4LinearityDeltaEV = u4Diff;
}

static inline int pAE_ProcessAE(cam_ae_handle_t *handle)
{
	int bFixTarget = property_get_int("ae.debug.fix_target", 0);
	bool bProfiling = (handle->uDbgLevel & DBG_PROFILING) != 0;
	int bForceWDR = property_get_int("ae.debug.force_wdr", 0);
	static PROF_t strProf;
	u32 u4Weight;

	if (property_get_int("ae.debug.scene", -1) >= 0)
		handle->eScene = property_get_int("ae.debug.scene", -1);
	if (bProfiling)
		pAE_Profiling(&strProf, "pAE_ProcessAE");

	pAE_CheckLinearity(handle);
	if (bFixTarget || handle->eOpMode == AE_OP_ENG) {
		handle->u4SceneTarget = handle->u4Target;
	} else {
		u4Weight = UNInterp(handle->strTargetWeightingByLinearityLUT, handle->u4LinearityDeltaEV);
		if (bForceWDR || (handle->bEnableWDR && handle->strWDR.bEnable == TRUE))
			handle->u4SceneTarget = pAE_GetWDRSceneTarget(handle);
		else if (handle->bOneShot)
			handle->u4SceneTarget = pAE_GetSceneTarget(handle);
		else
			handle->u4SceneTarget = pAE_WghtMix(u4Weight, pAE_GetSceneTarget(handle), handle->u4SceneTarget);
	}

	if (pAE_CheckAEAS(handle)) {
		if (!pAE_isConverged(handle) || handle->bForceReCal) {
			AE_DBG(DBG_SENSOR, "[%s] Done AGain/USec/DGain/Aperture:%d,%d,%d,%d\n", __FUNCTION__,
			       handle->strExpoVal.bAGainDone, handle->strExpoVal.bUSecDone,
			       handle->strExpoVal.bDGainDone, handle->strExpoVal.bApertureDone);
			if (handle->strExpoVal.bAGainDone == TRUE && handle->strExpoVal.bDGainDone == TRUE &&
			    handle->strExpoVal.bUSecDone == TRUE && handle->strExpoVal.bApertureDone == TRUE) {
				pAE_CalPvExpo(handle, &handle->strCurExpo, &handle->strNextExpo);
				if (bProfiling)
					pAE_Profiling(&strProf, "pAE_CalPvExpo");
				if (pAE_SetExposure(handle, handle->strNextExpo) == 0)
					AE_DBG(DBG_SENSOR, "[%s:%d] Cur:%d/%d/%d/%d, Next:%d/%d/%d/%d\n", __FUNCTION__,
					       handle->isp->FrameState->u4FrameCnt,
					       (int)handle->strCurExpo.i4TVxBASE, (int)handle->strCurExpo.i4SSVxBASE,
					       (int)handle->strCurExpo.i4DSVxBASE, (int)handle->strCurExpo.i4AVxBASE,
					       (int)handle->strCurExpo.i4BVxBASE, (int)handle->strNextExpo.i4TVxBASE,
					       (int)handle->strNextExpo.i4SSVxBASE, (int)handle->strNextExpo.i4DSVxBASE);
				handle->strCurExpo = handle->strNextExpo;
			} else {
				pAE_SetExposure(handle, handle->strCurExpo);
			}
			handle->bForceReCal = FALSE;
		} else {
			handle->strPreExpo = handle->strCurExpo;
			handle->strAEAS.u4StableY = handle->u4CurY;
			handle->strAEAS.u4UnStableCount = 0;
		}
	}
	if (bProfiling)
		pAE_Profiling(&strProf, "pAE_ProcessAE");
	return 0;
}

/* Halves the frame rate in the dark, and goes back when it is bright again. */
static inline void pAE_CheckLongShutter(cam_ae_handle_t *handle)
{
	s32 u460HzFPS[8] = { 40000, 30000, 24000, 20000, 17142, 15000, 13333, 12000 };
	bool bHighFPS = handle->u4CurFPS > 15000;
	s32 i4Up = handle->u4CurFPS * 2;
	s32 i4Down = handle->u4CurFPS >> 1;
	u8 u1LVx10 = handle->pAE_GetCurLV(handle);
	u32 u4UpIdx, u4DownIdx, u4Idx = 0;
	static bool OriDownFpsLowerThenTblLimit;
	static u32 u4Orifps;
	u32 i;

	for (i = 0; i < 7; i++) {
		if (handle->u4CurFPS < (u32)u460HzFPS[i] && handle->u4CurFPS >= (u32)u460HzFPS[i + 1])
			u4Idx = ABS((s32)(handle->u4CurFPS - u460HzFPS[i])) <
				ABS((s32)(u460HzFPS[i + 1] - handle->u4CurFPS)) ? i : i + 1;
	}
	u4UpIdx = u4Idx;
	u4DownIdx = u4Idx;
	for (i = 0; i < 7; i++) {
		if (i4Up < u460HzFPS[i] && i4Up >= u460HzFPS[i + 1])
			u4UpIdx = ABS(i4Up - u460HzFPS[i]) < ABS(u460HzFPS[i + 1] - i4Up) ? i : i + 1;
		if (i4Down < u460HzFPS[i] && i4Down >= u460HzFPS[i + 1])
			u4DownIdx = ABS(i4Down - u460HzFPS[i]) < ABS(u460HzFPS[i + 1] - i4Down) ? i : i + 1;
	}
	if (i4Down < u460HzFPS[7] && bHighFPS) {
		u4DownIdx = 7;
		OriDownFpsLowerThenTblLimit = TRUE;
		u4Orifps = handle->u4CurFPS;
	}

	if (u1LVx10 < handle->u4LongShutterLVx10Thd && bHighFPS) {
		if ((u32)u460HzFPS[u4DownIdx] != handle->u4CurFPS)
			pAE_SetFFPS(handle, eFPS_FIX, u460HzFPS[u4DownIdx]);
	} else if (u1LVx10 >= handle->u4LongShutterLVx10Thd + 15 && !bHighFPS) {
		if (OriDownFpsLowerThenTblLimit)
			pAE_SetFFPS(handle, eFPS_FIX, u4Orifps);
		else
			pAE_SetFFPS(handle, eFPS_FIX, u460HzFPS[u4UpIdx]);
	}
	/* The last two are swapped, as in SigmaStar's log. */
	AE_DBG(DBG_API, "[%s]----bHighFPS:%d, LVx10:%d, u4LongShutterLVx10Thd:%d, FPS:%d, Up:%d, Down:%d\n",
	       __FUNCTION__, bHighFPS, u1LVx10, handle->u4LongShutterLVx10Thd, handle->u4CurFPS,
	       (int)u460HzFPS[u4DownIdx], (int)u460HzFPS[u4UpIdx]);
}

/*
 * The highest brightness in the histogram, 0 to 255. When that one is empty
 * (it is with ae.debug.simpley) the next histogram counts, as in SigmaStar's.
 */
static inline u8 pAE_FindHistMaxY(cam_ae_handle_t *handle)
{
	int hist, i;

	for (hist = 1; hist < 3; hist++) {
		for (i = 127; i >= 0; i--) {
			if (handle->strAEStat.u4Hist[hist][i])
				return i * 2 + 1;
		}
	}
	return 0;
}

static inline void pAE_UpdateLV(cam_ae_handle_t *handle)
{
	handle->u4CurLVx10 = (handle->i4CurBV * 10 + 8192) / 16384 + 50;
}

/*
 * At the end of a frame: sets the ISP gain. While sensor gain and shutter are
 * still on their way, it goes to the new exposure in steps.
 */
static inline int pAE_ApplyGainShutterVE(cam_ae_handle_t *handle)
{
	static u32 u4TestCnt;
	static u32 u4NewGain;
	u32 FCnt = handle->isp->FrameState->u4FrameCnt;
	bool bSmooth = handle->bStable && handle->bForceReCal == FALSE;
	bool b_CalFrame = AlgoMgr_Check3ATrigger(eALGO3A_AE);
	bool b_dgain = FCnt == handle->strExpoVal.dgain_delay;
	u8 uSwitchTest;
	u32 u4USec, u4AGain, u4DGain;
	bool bChoice;
	u32 u4Cnt, u4DelayCntDiff;
	u32 u4CurISPGain, u4TargetGain;
	u64 u8CurExpo, u8PrevExpo, u8Target;
	u32 u4TotalW, u4Weight1;

	handle->uDbgLevel = property_get_int("ae.debug.level", 0);
	uSwitchTest = property_get_int("ae.debug.switch_test", 0);
	AE_DBG(DBG_SENSOR, "[%s] SwitchCase:%d, bCalFrame:%d (%d,%d)\n", __FUNCTION__, uSwitchTest, b_CalFrame,
	       handle->SyncFrameCnt, handle->isp->FrameState->u4FrameCnt);

	if (b_CalFrame && uSwitchTest) {
		handle->bForceReCal = TRUE;
		bChoice = u4TestCnt++ & 1;
		u4USec = handle->strExpoVal.u4SensorUSec;
		u4AGain = handle->strExpoVal.u4SensorGain;
		u4DGain = handle->strExpoVal.u4ISPGain;
		switch (uSwitchTest) {
		case 1:
			u4USec = bChoice ? 8333 : 33333;
			u4AGain = 1024;
			u4DGain = 1024;
			break;
		case 2:
			u4USec = 8333;
			u4AGain = bChoice ? 1024 : 4096;
			u4DGain = 1024;
			break;
		case 3:
			u4USec = 8333;
			u4AGain = 1024;
			u4DGain = bChoice ? 1024 : 4096;
			break;
		case 4:
			u4USec = bChoice ? 18955 : 10000;
			u4AGain = bChoice ? 4658 : 8129;
			u4DGain = 1024;
			break;
		case 5:
			u4USec = bChoice ? 30000 : 3701;
			u4AGain = bChoice ? 2104 : 1024;
			u4DGain = bChoice ? 1393 : 1024;
			break;
		case 6:
			u4USec = 30000;
			u4AGain = bChoice ? 2104 : 1024;
			u4DGain = 1024;
			break;
		case 7:
			u4USec = 8333;
			u4AGain = 1024;
			u4DGain = bChoice ? 1024 : handle->strExpoVal.u4HWISPMaxGain;
			break;
		case 99:
			u4USec = property_get_int("ae.debug.switch_test_usec", 0);
			u4AGain = property_get_int("ae.debug.switch_test_again", 0);
			u4DGain = property_get_int("ae.debug.switch_test_dgain", 0);
			AE_DBG(DBG_EXPO, "[%s] usec/again/dgain:%d/%d/%d\n", __FUNCTION__, u4USec, u4AGain, u4DGain);
			break;
		case 100:
			AE_DBG(DBG_EXPO, "[%s] pAE_SetMinMaxShutterUS\n", __FUNCTION__);
			pAE_SetMinMaxShutterUS(handle, 2, 25000);
			AE_DBG(DBG_EXPO, "[%s] pAE_SetMaxGains\n", __FUNCTION__);
			pAE_SetMaxGains(handle, 0x1000, 0x7000);
			AE_DBG(DBG_EXPO, "[%s] property_set\n", __FUNCTION__);
			property_set("ae.debug.switch_test", "0");
			break;
		}
		handle->strExpoVal.u4SensorGain = u4AGain;
		handle->strExpoVal.u4ISPGain = u4DGain;
		handle->strExpoVal.u4SensorUSec = u4USec;
		bSmooth = FALSE;
	} else if (!b_CalFrame && uSwitchTest) {
		bSmooth = TRUE;
	}

	if (handle->sensor && handle->state != AE_SM_PAUSE && handle->state != AE_SM_STOP &&
	    handle->eOpMode != AE_OP_CALI && handle->eOpMode != AE_OP_TUNING) {
		u4Cnt = MAX(handle->strExpoVal.uAGainDelayCnt + handle->strExpoVal.gain_delay,
			    handle->strExpoVal.uUsecDelayCnt + handle->strExpoVal.usec_delay);
		u4DelayCntDiff = u4Cnt - handle->isp->FrameState->u4FrameCnt;
		u4DelayCntDiff = (s32)u4DelayCntDiff < 2 ? 0 : u4DelayCntDiff - 1;
		AE_DBG(DBG_SENSOR, "[%s] u4DelayCntDiff:%d, FramCnt %d, DropCnt:%d, usec/gain/dgain delay %d, %d, %d\n",
		       __FUNCTION__, u4DelayCntDiff, handle->isp->FrameState->u4FrameCnt, 0,
		       handle->strExpoVal.usec_delay, handle->strExpoVal.gain_delay, handle->strExpoVal.dgain_delay);
		if (b_dgain) {
			AE_DBG(DBG_SENSOR, "[%s] Apply ISP Gain cnt %d\n", __FUNCTION__, FCnt);
			handle->isp->pHal_AE_SetISPDigitalGain(handle->isp, handle->strExpoVal.u4ISPGain);
			handle->sensor->sen_ctl.sen_AEStatusNotify(handle->sensor, 0);
			u4NewGain = 0;
			handle->strExpoVal.bDGainDone = TRUE;
		} else if (uSwitchTest == 0 && u4DelayCntDiff && handle->bAECalDone == TRUE) {
			u4CurISPGain = u4NewGain ? u4NewGain : handle->strExpoVal.u4PrevISPGain;
			u8CurExpo = (u64)handle->strExpoVal.u4SensorGain * handle->strExpoVal.u4SensorUSec *
				    handle->strExpoVal.u4ISPGain;
			u8PrevExpo = (u64)handle->strExpoVal.u4PrevSensorGain * handle->strExpoVal.u4PrevSensorUSec *
				     handle->strExpoVal.u4PrevISPGain;
			u8Target = (u8CurExpo * u4CurISPGain + (u8PrevExpo >> 1)) / MAX(u8PrevExpo, 1);
			u4TargetGain = CLAMP(u8Target, 1024, 12288);
			u4TargetGain = MIN((double)u4TargetGain, u4CurISPGain * 1.5);
			u4TotalW = (handle->strExpoVal.uMaxDelayCnt + 1) * 8;
			u4Weight1 = u4TotalW / 3 * u4DelayCntDiff;
			u4NewGain = ((u4TotalW - u4Weight1) * u4TargetGain + u4Weight1 * u4CurISPGain) / u4TotalW;
			handle->isp->pHal_AE_SetISPDigitalGain(handle->isp, u4NewGain);
			handle->sensor->sen_ctl.sen_AEStatusNotify(handle->sensor, 0);
			AE_DBG(DBG_SENSOR, "[%s] FCnt:%d, u4CurISPGain:%d, u4TargetGain:%d, u4DelayCntDiff:%d, TotalW/Weight1:%d/%d, u4NewGain:%d\n",
			       __FUNCTION__, handle->isp->FrameState->u4FrameCnt, u4CurISPGain, u4TargetGain,
			       u4DelayCntDiff, u4TotalW, u4Weight1, u4NewGain);
		}
		if (uSwitchTest == 0 && handle->eExpMode == AE_MODE_A && handle->bStable &&
		    handle->eFPSCtrl != eFPS_FLOAT_WO_STEP)
			pAE_CheckLongShutter(handle);
	}
	pAE_UpdateAppliedGain(handle, handle->isp->FrameState->u4FrameCnt + 1);

	if (handle->uDbgLevel & DBG_EXPO) {
		if (!b_CalFrame) {
			pAE_CalLumY(handle);
			handle->uHistMaxY = pAE_FindHistMaxY(handle);
		}
		handle->i4CurBV = pAE_GetBV(handle, handle->strCurExpo, handle->u4AvgY);
		pAE_UpdateLV(handle);
		AE_DBG(DBG_EXPO, AE_APPLY_FMT, __FUNCTION__, handle->bAECalDone, bSmooth, (int)handle->i4CurBV,
		       handle->u4CurY, handle->u4PredY, handle->u4SceneTarget, handle->eFlicker, handle->u4CurFPS,
		       handle->isp->FrameState->u4FrameCnt, 0, 0, b_dgain, handle->strExpoVal.usec_delay,
		       handle->strExpoVal.gain_delay, handle->strExpoVal.dgain_delay,
		       handle->strExpoVal.u4SensorUSec, handle->strExpoVal.u4SensorGain,
		       handle->strExpoVal.u4ISPGain, handle->strExpoVal.u4Fnx10);
	}
	return 0;
}

static int pAE_StateMachine(cam_ae_handle_t *handle)
{
	int bEnableAE = property_get_int("ae.debug.ae_enable", 1);
	int rc;

	if (AlgoMgr_Check3ATrigger(eALGO3A_AE) == TRUE) {
		AE_DBG(DBG_SENSOR, "[%s] AE FrameCnt:%d, State:%d, AvgY:%d, RunLenght:%d\n", __FUNCTION__,
		       handle->isp->FrameState->u4FrameCnt, handle->state, handle->u4AvgY,
		       handle->isp->strTaskOrder.RunLength);
		pthread_mutex_lock(&handle->CmdMutex);
		handle->SyncFrameCnt = handle->isp->FrameState->u4FrameCnt;
		rc = pAE_CalLumY(handle);
		handle->i4CurBV = pAE_GetBV(handle, handle->strCurExpo, handle->u4AvgY);
		handle->u4Target = UNInterp(handle->strTargetLut, handle->i4CurBV);
		pAE_UpdateLV(handle);
		handle->bIrLedOn = pAE_needIRLED(handle);
		handle->bStable = pAE_isStable(handle);
		handle->uHistMaxY = pAE_FindHistMaxY(handle);
		if (rc != 0 && handle->state == AE_SM_CAL && handle->error_cnt < 3) {
			handle->error_cnt++;
			AE_ERR("$$$$$$$$ Unreliable stat $$$$$$$$\n");
			pthread_mutex_unlock(&handle->CmdMutex);
			return -1;
		}
		handle->error_cnt = 0;
		handle->i4EVCompValue = (handle->i4EVComp << 14) / (s32)handle->u4EVCompGrad;

		switch (handle->state) {
		case AE_SM_START:
			pAE_InitSensorParameters(handle);
			/* APEX values in fields that hold a gain and a time, as in SigmaStar's. */
			handle->strExpoVal.u4PrevSensorGain = GAIN2SV(handle->u4InitGain);
			handle->strExpoVal.u4PrevSensorUSec = US2TV(handle->u4InitShutter);
			handle->u4CurLVx10 = 0;
			handle->strCurExpo.i4AVxBASE = FN2AV(handle->u4InitFNum);
			handle->strCurExpo.i4TVxBASE = US2TV(handle->u4InitShutter);
			handle->strCurExpo.i4SSVxBASE = GAIN2SV(handle->u4InitGain);
			handle->strCurExpo.i4DSVxBASE = 0;
			handle->strCurExpo.i4BVxBASE = handle->strCurExpo.i4TVxBASE + handle->strCurExpo.i4AVxBASE -
						       (handle->strCurExpo.i4SSVxBASE + handle->strCurExpo.i4DSVxBASE);
			handle->bStable = 0;
			pAE_SetExposure(handle, handle->strCurExpo);
			handle->state = AE_SM_CAL;
			break;
		case AE_SM_RESUME:
			handle->state = AE_SM_CAL;
			break;
		case AE_SM_CAL:
			handle->bAECalDone = FALSE;
			if (handle->eOpMode != AE_OP_CALI && bEnableAE == 1)
				pAE_ProcessAE(handle);
			handle->bAECalDone = TRUE;
			break;
		case AE_SM_PAUSE:
			break;
		case AE_SM_EXIT:
			handle->bSMExitFlag = TRUE;
			break;
		default:
			break;
		}
		handle->u4PreAvgY = handle->u4AvgY;
		handle->u4PreY = handle->u4CurY;
		if (property_get_int("ae.debug.hist", -1) >= 0)
			handle->eHistType = property_get_int("ae.debug.hist", -1);
		else
			handle->eHistType = AE_HIST_RGB;
		pthread_mutex_unlock(&handle->CmdMutex);

		pthread_mutex_lock(&handle->MutexAECalDone);
		pthread_cond_signal(&handle->CondAECalDone);
		pthread_mutex_unlock(&handle->MutexAECalDone);
	}
	pAE_ApplyGainShutterVE(handle);
	return 0;
}

static void pAE_TESTPIN(cam_ae_handle_t *handle)
{
}

/* Weights for the grid that fall off from its middle: average, center, spot. */
static inline void pAE_CalWght(cam_ae_handle_t *handle)
{
	u32 u4W = handle->strAEStat.strWins[0].u4NumX;
	u32 u4H = handle->strAEStat.strWins[0].u4NumY;
	double fCenterX = u4W - 1;
	double fCenterY = u4H - 1;
	double fMaxR = MAX(pow(fCenterY * fCenterY + fCenterX * fCenterX, 0.5) * 0.5, 1.0);
	double fSigma, fMax, fX, fY, fR;
	u32 u4Type, x, y;

	for (u4Type = 0; u4Type < AE_WGT_END; u4Type++) {
		fSigma = u4Type == AE_AVERAGE ? 100.0 : u4Type == AE_SPOT ? 0.1 : 0.88;
		fMax = exp(-0.0 / fSigma);
		for (x = 0; x < u4W; x++) {
			for (y = 0; y < u4H; y++) {
				if (fCenterX < 1.0 || fCenterY < 1.0) {
					handle->u4Wghts[u4Type][y * 32 + x] = 256;
					continue;
				}
				fX = x - fCenterX * 0.5;
				fY = (s32)y - fCenterY * 0.5;
				fR = pow(fX * fX + fY * fY, 0.5);
				handle->u4Wghts[u4Type][y * 32 + x] = exp(-(fR / fMaxR) / fSigma) * 256.0 / fMax;
			}
		}
	}
}

/*
 * The defaults, used until the configuration file is read. The second list of
 * a table is its input: brightness or exposure values in APEX steps, 16384 for
 * one stop.
 */
static const INTP_LUT strConvRatio = { 4, { 921, 614, 512, 819 }, { 10, 47, 47, 200 } };

static const INTP_LUT strTargetLut = { 1, { 47 }, { 47 } };

static const INTP_LUT strLinearity = { 4, { 820, 128, 64, 0 }, { 0, 1024, 2048, 4096 } };

static const AE_SCENE_DR strSceneDR = {
	.strBrightPcentByLUT = { 2, { 100, 120 }, { 0, 65536 } },
	.u4BTSortBlockYWeighting = 384,
	.strDarkPcentByLUT = { 3, { 250, 200, 150 }, { -81920, -16384, 65536 } },
	.u4DTSortBlockYWeighting = 512,
};

static const AE_STRATEGY_BTDT strStrategyBTDT = {
	.strBrightTone = {
		.eHistOp = AE_HIST_OP_ACC_PCENT,
		.eStartPoint = AE_TONE_BRIGHT,
		.bSkip = FALSE,
		.strTotalPcentByLUT = { 3, { 40, 80, 80 }, { -32768, 0, 131072 } },
		.strTargetByLUT = { 3, { 74, 134, 152 }, { 32768, 122884, 213000 } },
	},
	.strDarkTone = {
		.eHistOp = AE_HIST_OP_ACC_PCENT,
		.eStartPoint = AE_TONE_DARK,
		.bSkip = FALSE,
		.strTotalPcentByLUT = { 3, { 700, 600, 500 }, { -32768, 65536, 114688 } },
		.strTargetByLUT = { 3, { 16, 18, 18 }, { -32768, 65536, 131072 } },
	},
};

static const AE_TONEBALANCE_TARGET strToneBalanceInit = {
	.bEnable = TRUE,
	.strBrightTone = {
		.eHistOp = AE_HIST_OP_ACC_PCENT,
		.eStartPoint = AE_TONE_BRIGHT,
		.bSkip = FALSE,
		.strTotalPcentByLUT = { 3, { 40, 75, 75 }, { -32768, 0, 131072 } },
		.strTargetByLUT = { 4, { 122, 74, 132, 144 }, { 0, 32768, 122884, 213000 } },
	},
	.strBTTargetByBV = { 3, { 1024, 320, 0 }, { -81920, 0, 81920 } },
	.strBTBYWghtLUT = { 3, { 128, 320, 448 }, { -16384, 0, 131072 } },
	.strMidDarkToneLimit = {
		.eHistOp = AE_HIST_OP_ACC_PCENT,
		.eStartPoint = AE_TONE_BRIGHT,
		.bSkip = FALSE,
		.strTotalPcentByLUT = { 1, { 500, 500, 500 }, { -32768, 65536, 114688 } },
		.strTargetByLUT = { 1, { 144, 150, 155 }, { -32768, 65536, 131072 } },
	},
	.strMidTone = {
		.eHistOp = AE_HIST_OP_ACC_PCENT,
		.eStartPoint = AE_TONE_BRIGHT,
		.bSkip = TRUE,
		.strTotalPcentByLUT = { 2, { 600, 750 }, { -81920, 262144 } },
		.strTargetByLUT = { 3, { 18, 20, 22 }, { -32768, 65536, 131072 } },
	},
	.strDarkTone = {
		.eHistOp = AE_HIST_OP_ACC_PCENT,
		.eStartPoint = AE_TONE_DARK,
		.bSkip = FALSE,
		.strTotalPcentByLUT = { 3, { 700, 520, 420 }, { -32768, 65536, 114688 } },
		.strTargetByLUT = { 3, { 12, 13, 13 }, { -32768, 65536, 131072 } },
	},
	.u4DTBlockYWeighting = 128,
};

static const AE_STRATEGY_PARAM StrategyParam = {
	.eStrategy = AE_STGY_AUTO,
	.u4Weighting = 1024,
	.strUpperBound = { 3, { 23, 30, 30 }, { -65536, 0, 81920 } },
	.strLowerBound = { 3, { 23, 23, 23 }, { -65536, 0, 81920 } },
};

static const AE_FGBGBALANCE_TARGET strFgBgBalance = {
	.u4FgWinRatio = 819,
	.bBackLightEnable = FALSE,
	.u4BLHistPcent = 400,
	.u4BLHistWeighting = 819,
	.strBackLightProbLUT = { 2, { 0, 1024 }, { 81920, 147456 } },
	.strBackLightBVProbLUT = { 2, { 0, 1024 }, { 32768, 98304 } },
	.u4BackLightTarget = 26,
	.bCenterOverExpoEnable = FALSE,
	.u4COEHistPcent = 100,
	.u4COEHistWeighting = 512,
	.strCOEProbLUT = { 3, { 0, 512, 1024 }, { 81920, 114688, 147456 } },
	.u4COETarget = 142,
};

static const AE_WDR_SPEC strWDR = {
	.bEnable = TRUE,
	.strWDRRefBlkYPcentLUT = { 5, { 80, 80, 50, 40, 40 }, { -16384, 0, 49152, 81920, 163840 } },
	.strWDRRefBlkYWghtLUT = { 7, { 128, 128, 128, 96, 64, 64, 32 }, { -16384, 0, 49152, 81920, 114688, 139264, 163840 } },
	.strWDRBTSkipPcent = { 4, { 0, 0, 40, 60 }, { -81920, 0, 147456, 163840 } },
	.strWDRBrightTone = {
		.eHistOp = AE_HIST_OP_ACC_PCENT,
		.eStartPoint = AE_TONE_BRIGHT,
		.bSkip = FALSE,
		.strTotalPcentByLUT = { 5, { 90, 90, 85, 80, 80 }, { -32768, 0, 49152, 81920, 163840 } },
		.strTargetByLUT = { 3, { 90, 128, 148 }, { 32768, 122884, 213000 } },
	},
	.strWDRTarget = { 3, { 47, 50, 55 }, { -81920, 0, 163840 } },
	.strWDRBTUpper = { 3, { 0, 0, 0 }, { -81920, 0, 163840 } },
	.strWDRBTLower = { 3, { 30, 30, 30 }, { -81920, 0, 163840 } },
	.bDTHit = FALSE,
	.strWDRDTTarget = { 3, { 12, 8, 5 }, { 32768, 65536, 98304 } },
	.strWDRDTUpper = { 3, { 35, 35, 35 }, { -81920, 0, 163840 } },
	.strWDRDTLower = { 3, { 30, 30, 30 }, { -81920, 0, 163840 } },
	.strWDRMTPcent = { 2, { 700, 600, 0 }, { -81920, 0, 163840 } },
	.strWDRMTTarget = { 4, { 32, 32, 36, 120 }, { -81920, 0, 114688, 163840 } },
	.eBlendOpt = eWDR_BLND_BRIGHTAREA,
	.u4MaxDTRatio = 1536,
	.strWDRTargetByFixRatio = { 3, { 600, 800, 1024 }, { -81920, 0, 163840 } },
	.strWDRTargetByFlatRatio = { 3, { 0, 512, 1024 }, { 1024, 1126, 1331 } },
};

static const AE_AS ASInit = {
	.bEnable = FALSE,
	.u4StableY = 47,
	.u4UnStableCount = 9,
	.u4BrightYDiffThd = 47,
	.u4UnStableBrightCountThd = 6,
	.u4DarkYDiffThd = 47,
	.u4UnStableDarkCountThd = 8,
};

static const AE_EXPO_TBL gPvTbl60Hz = {
	.u4NumPoints = 5,
	.ExpoTbl = {
		{ 22, 122, 1024, 1024 },
		{ 22, 16666, 2048, 2048 },
		{ 22, 16666, 4096, 4096 },
		{ 22, 33332, 4096, 4096 },
		{ 22, 33332, 8192, 8192 },
	},
};

static int pAE_InitParameters(cam_ae_handle_t *handle)
{
	AE_EV_CONV strExpoConv;
	AE_MANUAL_PLAIN_EXP strManualPlainExp = { 18, 1024, 1024, 10000 };

	pthread_mutex_init(&handle->CmdMutex, NULL);
	pthread_cond_init(&handle->CmdCond, NULL);

	handle->eHistType = AE_HIST_RGB;
	handle->error_cnt = 0;
	handle->u4AppliedGain = 1024;
	handle->eScene = AE_SCENE_NONE;
	handle->u4NightSceneExtNum = 1;
	handle->strAEAS = ASInit;
	handle->u2CnvgRatio = 80;
	handle->strConvRatio = strConvRatio;
	handle->u4Target = 47;
	handle->u2ConvIntoStableThd = 2;
	handle->u2ConvOutStableThd = 3;
	handle->strTargetLut = strTargetLut;
	handle->u4SceneTarget = 47;
	handle->u4EVCompGrad = 3;
	handle->i4EVComp = 0;
	handle->u4CurY = 0;
	handle->uHistMaxY = 0;
	handle->eFlicker = BANDING_60HZ;
	handle->eFlickerMode = AE_FLICKER_MANUAL;
	handle->bFlashOn = FALSE;
	handle->bOneShot = FALSE;
	handle->bUseDgain2CompBanding = FALSE;
	handle->bForceReCal = FALSE;
	handle->state = AE_SM_START;
	handle->eExpMode = AE_MODE_A;
	handle->eOpMode = AE_OP_NORMAL;
	handle->strAEStat.eWinWght = AE_CENTER_WGHT;
	handle->eFPSCtrl = eFPS_FIX;
	handle->eShutterCompGain = COMP_BY_ISP_GAIN;
	handle->u4CurFPS = 30000;
	handle->u4FPSGetFromSetFFPS = 30000;
	handle->u4InitShutter = 33333;
	handle->u4InitGain = 1024;
	handle->u4InitFNum = 28;
	handle->bEnableWDR = FALSE;
	handle->u2IRFeedBakckRatio = 10000;
	handle->u2IRFeedBakckRatioPre = 10000;
	handle->u2IR_idx = 0;
	handle->bDoFastAE = TRUE;

	handle->strPlainExpoTbl = gPvTbl60Hz;
	handle->user_setting.strPlainExpoTbl = handle->strPlainExpoTbl;
	pAE_ConvExpoTbl(&handle->strCurExpoTbl, &handle->strPlainExpoTbl);
	handle->strExpoVal.gain_delay = 0;
	handle->strExpoVal.usec_delay = 0;

	strExpoConv.bRefLV = TRUE;
	strExpoConv.strPlainExpo.u4FNumx10 = handle->sensor ? handle->sensor->f_number : 28;
	strExpoConv.strPlainExpo.u4ExpoUSec = 8333;
	strExpoConv.strPlainExpo.u4StdISO = 100;
	strExpoConv.strPlainExpo.u4LVx10 = 100;
	strExpoConv.eOption = AE_GEN_TV;
	pAE_Plain2Apex(handle, &strExpoConv);
	handle->strCurExpo = strExpoConv.strApexExpo;

	handle->strCaliData.u4ISO100Gain = 1024;
	handle->strCaliData.u4MinISO = 100;
	handle->strCaliData.i4BVOffset = 0;
	handle->strCaliData.i4AVOffset = 0;
	AlgoMgr_GetModuleFN(&handle->strCaliData.u4ModuleFN);

	handle->strTargetWeightingByLinearityLUT = strLinearity;
	handle->strSceneDR = strSceneDR;
	handle->strStrategyBTDT = strStrategyBTDT;
	handle->strToneBalance = strToneBalanceInit;
	handle->strStrategyParam = StrategyParam;
	handle->strFgBgBalance = strFgBgBalance;
	handle->strIrLED.i4Max = -20;
	handle->strIrLED.i4Min = -30;
	handle->bIrLedOn = FALSE;
	handle->u4GridNum = 5;
	handle->u4SearchRange = 10;

	handle->strExpoVal.u4SensorGain = 1024;
	handle->strExpoVal.u4PrevSensorGain = 1024;
	handle->strExpoVal.u4SensorUSec = 33333;
	handle->strExpoVal.u4PrevSensorUSec = 33333;
	handle->strExpoVal.u4Fnx10 = 16;
	handle->strExpoVal.u4PrevFnx10 = 16;
	handle->strExpoVal.u4ShutterStepGain = 1024;
	handle->strExpoVal.u4HWSensorMaxGain = 1024 * 1024;
	handle->strExpoVal.u4HWSensorMinGain = 1024;
	handle->strExpoVal.u4HWSensorMaxUS = 1000000;
	handle->strExpoVal.u4HWSensorMinUS = 1;
	handle->strExpoVal.u4HWISPMaxGain = 0x3fff;
	handle->strExpoVal.bLimited = FALSE;
	handle->strExpoVal.u4MinISPGain = 1024;
	handle->strExpoVal.u4MinSensorGain = 1024;
	handle->strExpoVal.u4MinShutter = 1;
	handle->strExpoVal.u4MaxISPGain = 0x3fff;
	handle->strExpoVal.u4MaxSensorGain = 1024 * 1024;
	handle->strExpoVal.u4MaxShutter = 250000;

	handle->u4LongShutterLVx10Thd = 35;
	handle->i4_K1_Of_IR_Index_x10000 = -208930;
	handle->u2IRFeedBakckRatioMinLimit = 1;
	handle->u2TotalMaxLimit = 240;
	handle->u2TotalMaxLimitBackup = 240;
	handle->u2IRMaxLimit = 0;
	handle->u2IRMaxLimitBackup = 0;
	handle->strWDR = strWDR;

	if (property_get_int("ae.debug.skip_cfg", 0) == 0)
		pAE_GetParamFromCfg(handle);
	pAE_CalWght(handle);

	handle->bSMExitFlag = FALSE;
	handle->u4SceneTarget = handle->u4Target;
	handle->state = AE_SM_START;
	handle->user_setting.u4Target = handle->u4Target;
	handle->user_setting.u4SceneTarget = handle->u4SceneTarget;
	handle->user_setting.u4EVCompGrad = handle->u4EVCompGrad;
	handle->user_setting.i4EVComp = handle->i4EVComp;
	handle->user_setting.strConvRatio = handle->strConvRatio;
	handle->user_setting.u2ConvIntoStableThd = handle->u2ConvIntoStableThd;
	handle->user_setting.u2ConvOutStableThd = handle->u2ConvOutStableThd;
	handle->user_setting.strStrategyParam = handle->strStrategyParam;
	handle->user_setting.eFlicker = handle->eFlicker;
	handle->user_setting.eFlickerMode = handle->eFlickerMode;
	handle->user_setting.strPlainExpo = strManualPlainExp;
	handle->user_setting.strApexExpo = strExpoConv.strApexExpo;
	handle->strManualExp = handle->user_setting.strApexExpo;
	handle->user_setting.eWinWght = handle->strAEStat.eWinWght;
	handle->user_setting.eChangeWinWght = AE_WGT_END;
	memcpy(handle->user_setting.u4Wghts, handle->u4Wghts, sizeof(handle->user_setting.u4Wghts));
	handle->user_setting.eSceneMode = handle->eSceneMode;
	handle->user_setting.eScene = handle->eScene;
	handle->user_setting.strIrLED = handle->strIrLED;
	handle->user_setting_changed = FALSE;
	return 0;
}

static inline void pAE_InitFuncPtr(cam_ae_handle_t *handle)
{
	handle->pAE_SetNthWin = pAE_SetNthWin;
	handle->release = ae_handle_release;
	handle->pAE_StateMachine = pAE_StateMachine;
	handle->pAE_Enable = pAE_Enable;
	handle->pAE_Disable = pAE_Disable;
	handle->pAE_Pause = pAE_Pause;
	handle->pAE_Resume = pAE_Resume;
	handle->pAE_GetSMState = pAE_GetSMState;
	handle->pAE_TESTPIN = pAE_TESTPIN;
	handle->pAE_SetTarget = pAE_SetTarget;
	handle->pAE_GetTarget = pAE_GetTarget;
	handle->pAE_SetExpMode = pAE_SetExpMode;
	handle->pAE_GetExpMode = pAE_GetExpMode;
	handle->pAE_SetOpMode = pAE_SetOpMode;
	handle->pAE_SetSV = pAE_SetSV;
	handle->pAE_GetSV = pAE_GetSV;
	handle->pAE_SetTV = pAE_SetTV;
	handle->pAE_GetTV = pAE_GetTV;
	handle->pAE_SetAV = pAE_SetAV;
	handle->pAE_GetAV = pAE_GetAV;
	handle->pAE_SetManualExpo = pAE_SetManualExpo;
	handle->pAE_GetManualExpo = pAE_GetManualExpo;
	handle->pAE_GetCurExpo = pAE_GetCurExpo;
	handle->pAE_SetManualExpoWGain = pAE_SetManualExpoWGain;
	handle->pAE_GetManualExpoWGain = pAE_GetManualExpoWGain;
	handle->pAE_GetCurExpoWGain = pAE_GetCurExpoWGain;
	handle->pAE_SetMinMaxShutterUS = pAE_SetMinMaxShutterUS;
	handle->pAE_GetMinMaxShutterUS = pAE_GetMinMaxShutterUS;
	handle->pAE_SetMinMaxAperture = pAE_SetMinMaxAperture;
	handle->pAE_GetMinMaxAperture = pAE_GetMinMaxAperture;
	handle->pAE_SetLongShutterLVx10Thd = pAE_SetLongShutterLVx10Thd;
	handle->pAE_GetLongShutterLVx10Thd = pAE_GetLongShutterLVx10Thd;
	handle->pAE_SetMaxGains = pAE_SetMaxGains;
	handle->pAE_GetMaxGains = pAE_GetMaxGains;
	handle->pAE_SetMinGains = pAE_SetMinGains;
	handle->pAE_GetMinGains = pAE_GetMinGains;
	handle->pAE_SetPlainExpTbl = pAE_SetPlainExpTbl;
	handle->pAE_GetPlainExpTbl = pAE_GetPlainExpTbl;
	handle->pAE_SetEVComp = pAE_SetEVComp;
	handle->pAE_GetEVComp = pAE_GetEVComp;
	handle->pAE_SetEVGrad = pAE_SetEVGrad;
	handle->pAE_GetEVGrad = pAE_GetEVGrad;
	handle->pAE_SetCaliType = pAE_SetCaliType;
	handle->pAE_SetFastMode = pAE_SetFastMode;
	handle->pAE_SetConvergeThd = pAE_SetConvergeThd;
	handle->pAE_GetConvergeThd = pAE_GetConvergeThd;
	handle->pAE_SetConvergeSpeed = pAE_SetConvergeSpeed;
	handle->pAE_GetConvergeSpeed = pAE_GetConvergeSpeed;
	handle->pAE_SetAEStrategy = pAE_SetAEStrategy;
	handle->pAE_GetAEStrategy = pAE_GetAEStrategy;
	handle->pAE_SetAEStrategyProp = pAE_SetAEStrategyProp;
	handle->pAE_GetAEStrategyProp = pAE_GetAEStrategyProp;
	handle->pAE_isStable = pAE_isStable;
	handle->pAE_isReachBoundary = pAE_isReachBoundary;
	handle->pAE_needFlash = pAE_needFlash;
	handle->pAE_SetFlash = pAE_SetFlash;
	handle->pAE_Plain2Apex = pAE_Plain2Apex;
	handle->pAE_Apex2Plain = pAE_Apex2Plain;
	handle->pAE_GetISO2Gain = pAE_GetISO2Gain;
	handle->pAE_GetSV2Gain = pAE_GetSV2Gain;
	handle->pAE_GetTV2USec = pAE_GetTV2USec;
	handle->pAE_GetLV = pAE_GetLV;
	handle->pAE_GetCurLV = pAE_GetCurLV;
	handle->pAE_GetCurBV = pAE_GetCurBV;
	handle->pAE_SetNightVisionThd = pAE_SetNightVisionThd;
	handle->pAE_needIRLED = pAE_needIRLED;
	handle->pAE_SetCalibrationData = pAE_SetCalibrationData;
	handle->pAE_GetAvgY = pAE_GetAvgY;
	handle->pAE_GetHist = pAE_GetHist;
	handle->pAE_GetLumY = pAE_GetLumY;
	handle->pAE_SetAEWinWgtType = pAE_SetAEWinWgtType;
	handle->pAE_SetAEWinWgt = pAE_SetAEWinWgt;
	handle->pAE_GetAEWinWgtType = pAE_GetAEWinWgtType;
	handle->pAE_GetAEWinWgt = pAE_GetAEWinWgt;
	handle->pAE_GetNumWin = pAE_GetNumWin;
	handle->pAE_SetAEWin = pAE_SetWindow;
	handle->pAE_GetFFPS = pAE_GetFFPS;
	handle->pAE_SetFFPS = pAE_SetFFPS;
	handle->pAE_SetISO = pAE_SetISO;
	handle->pAE_GetISO = pAE_GetISO;
	handle->pAE_SetGain = pAE_SetGain;
	handle->pAE_GetGain = pAE_GetGain;
	handle->pAE_GetScene = pAE_GetScene;
	handle->pAE_SetScene = pAE_SetScene;
	handle->pAE_GetFlicker = pAE_GetFlicker;
	handle->pAE_SetFlicker = pAE_SetFlicker;
	handle->pAE_SetFlickerMode = pAE_SetFlickerMode;
	handle->pAE_GetFlickerMode = pAE_GetFlickerMode;
	handle->pAE_GetMV = pAE_GetMV;
	handle->pAE_GetAvgRGB = pAE_GetAvgRGB;
	handle->pAE_GetWDRRatio = pAE_GetWDRRatio;
	handle->pAE_SetWDREnable = pAE_SetWDREnable;
	handle->pAE_GetWDREnable = pAE_GetWDREnable;
	handle->pAE_GetDebugInfo = pAE_GetDebugInfo;
	handle->pAE_SetDebugInfoByItem = pAE_SetDebugInfoByItem;
	handle->pAE_GetDebugInfoByItem = pAE_GetDebugInfoByItem;
	handle->pAE_GetParamFromCfg = pAE_GetParamFromCfg;
	handle->pAE_SetParamToCfg = pAE_SetParamToCfg;
}

u32 ae_handle_init(void *handle, isp_hal_handle_t *isp, struct __camsensor_handle_t *sensor)
{
	AE_WIN win0 = { 1003, 870, 0, -4, 0, 0 };
	AE_WIN win1 = { 409, 409, 0, 0, 1, 1 };

	pthread_mutex_lock(&gOpenCloseBarrier);
	if (singleton) {
		*(cam_ae_handle_t **)handle = singleton;
		ref_count++;
		pthread_mutex_unlock(&gOpenCloseBarrier);
		return 0;
	}

	singleton = gAEHandles;
	ref_count++;
	pthread_mutex_init(&singleton->CmdMutex, NULL);
	pthread_cond_init(&singleton->CmdCond, NULL);
	pthread_mutex_init(&singleton->MutexAECalDone, NULL);
	pthread_cond_init(&singleton->CondAECalDone, NULL);
	pAE_InitFuncPtr(singleton);
	singleton->sensor = sensor;
	singleton->isp = isp;

	pAE_InitParameters(singleton);
	pAE_InitSensorParameters(singleton);
	win0.u4NumX = singleton->strAEStat.strWins[0].u4NumX;
	win0.u4NumY = singleton->strAEStat.strWins[0].u4NumY;
	pAE_SetNthWin(singleton, 0, win0);
	pAE_SetNthWin(singleton, 1, win1);

	if (singleton->sensor && singleton->sensor->isp_type != CAMSENSOR_ISP_SOC) {
		if (singleton->isp->pHal_RegCallback(singleton->isp, ISP_CB_AE, ISP_CB_FUNC, singleton->pAE_StateMachine,
						     singleton) != 0) {
			AE_ERR("Cannot register ISP_CB_AE\n");
			goto err;
		}
		if (singleton->isp->pHal_RegCallback(singleton->isp, ISP_CB_VS, ISP_CB_FUNC, pAE_ApplyGainShutterVS,
						     singleton) != 0) {
			AE_ERR("Cannot register ISP_CB_VS\n");
			goto err;
		}
		if (singleton->isp->pHal_RegCallback(singleton->isp, ISP_CB_VS, ISP_CB_FUNC, pAE_ProcessCMD,
						     singleton) != 0) {
			AE_ERR("Cannot register pAE_ProcessCMD to ISP_CB_VS\n");
			goto err;
		}
	}
	*(cam_ae_handle_t **)handle = singleton;
	pthread_mutex_unlock(&gOpenCloseBarrier);
	return 0;
err:
	pthread_mutex_unlock(&gOpenCloseBarrier);
	return -1;
}

u32 ae_handle_release(struct __cam_ae_handle_t *handle)
{
	pthread_mutex_lock(&gOpenCloseBarrier);
	ref_count--;
	if (ref_count == 0 && singleton) {
		if (handle->sensor && handle->sensor->isp_type != CAMSENSOR_ISP_SOC) {
			handle->pAE_Disable(handle);
			handle->isp->pHal_UnRegCallback(handle->isp, ISP_CB_VS, pAE_ApplyGainShutterVS);
			handle->isp->pHal_UnRegCallback(handle->isp, ISP_CB_AE, handle->pAE_StateMachine);
			handle->isp->pHal_UnRegCallback(handle->isp, ISP_CB_VS, pAE_ProcessCMD);
		}
		singleton = NULL;
		pthread_mutex_destroy(&handle->MutexAECalDone);
		pthread_cond_destroy(&handle->CondAECalDone);
	}
	pthread_mutex_unlock(&gOpenCloseBarrier);
	return 0;
}
