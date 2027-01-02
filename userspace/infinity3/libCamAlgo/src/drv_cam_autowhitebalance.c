#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "isp_log.h"
#include "isp_sys_api.h"
#include "camlog.h"
#include "algo_mgr.h"
#include "dbg_id.h"
#include "dbg_info.h"
#include "drv_ms_rwcfg.h"
#include "drv_ms_ispcfg.h"
#include "drv_ms_camera_sensor.h"
#include "isp_file_mgr.h"
#include "drv_cam_autowhitebalance.h"

#define AWB_STATIS_W 128
#define AWB_STATIS_H 90
#define AWB_LV_NUM 18
#define AWB_USER_NUM 4
#define AWB_SPECIAL_NUM 5
#define AWB_GAIN_MAX 0x1fff
#define AWB_AREA_MAX 800

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define CLIP_GAIN(x) MAX(0, MIN((s32)(x), AWB_GAIN_MAX))

enum {
	AWB_CT_HIGH_1 = 0,
	AWB_CT_HIGH_2 = 1,
	AWB_CT_HIGH_3 = 2,
	AWB_CT_6500K = 3,
	AWB_CT_5000K = 4,
	AWB_CT_4000K = 5,
	AWB_CT_3000K = 6,
	AWB_CT_2300K = 7,
	AWB_CT_1500K = 8,
	AWB_CT_1000K = 9,
	AWB_CT_NUM = 10,
};

enum {
	AWB_SPECIAL_GREEN1 = 0,
	AWB_SPECIAL_GREEN2 = 1,
	AWB_SPECIAL_DARKSKIN = 2,
	AWB_SPECIAL_RED = 3,
	AWB_SPECIAL_BLUE = 4,
	AWB_SPECIAL_TOTAL = 8,
};

enum {
	AWB_GAIN_1 = 0,
	AWB_GAIN_2 = 1,
	AWB_GAIN_MIX_1 = 2,
	AWB_GAIN_MIX_2 = 3,
	AWB_GAIN_PREFER_1 = 4,
	AWB_GAIN_USER = 5,
	AWB_GAIN_NORMAL = 6,
	AWB_GAIN_COMP = 7,
	AWB_GAIN_PRE = 8,
	AWB_GAIN_TARGET = 9,
	AWB_GAIN_TYPE_NUM = 10,
};

typedef struct {
	u32 u4NumParams;
	char u8Params[16][32];
} TESTPIN_t;

static cam_awb_handle_t *awbsingleton;
static pthread_mutex_t gOpenCloseBarrier = PTHREAD_MUTEX_INITIALIZER;

ISP_AWB_AVGS AwbIspStatis[AWB_STATIS_W * AWB_STATIS_H];
AWB_RGBG_RATIO_STATIS AwbRGBGRatioStatis[AWB_STATIS_W * AWB_STATIS_H];

AWB_LIGHT_AREA AwbCaliLightArea[AWB_CT_NUM];
AWB_LIGHT_AREA AwbCaliSpecialArea[AWB_SPECIAL_TOTAL];

AWB_LIGHT_AREA AwbSpecialArea[AWB_SPECIAL_TOTAL] = {
	{ 54, 36, 54, 28, 68, 28, 68, 36 },
	{ 59, 41, 59, 36, 65, 36, 65, 41 },
	{ 84, 65, 84, 56, 94, 56, 94, 65 },
	{ 105, 55, 105, 49, 125, 49, 125, 55 },
	{ 1, 1, 1, 1, 1, 1, 1, 1 },
	{ 1, 1, 1, 1, 1, 1, 1, 1 },
	{ 1, 1, 1, 1, 1, 1, 1, 1 },
	{ 1, 1, 1, 1, 1, 1, 1, 1 },
};

AWB_RBGAIN AwbCaliLightGain[9];

AWB_RBGAIN AwbLightGain[9] = {
	{ 1828, 1329 },
	{ 1670, 1623 },
	{ 1468, 1891 },
	{ 1249, 2230 },
	{ 1063, 2505 },
	{ 887, 2706 },
	{ 780, 2600 },
	{ 1500, 1800 },
	{ 1560, 1700 },
};

u16 AwbDynamicCTWeight[2][AWB_CT_NUM] = {
	{ 10, 20, 100, 200, 100, 20, 10, 10, 10, 10 },
	{ 10, 20, 100, 200, 100, 20, 10, 10, 10, 10 },
};

u16 AwbLvWeight[AWB_CT_NUM][AWB_LV_NUM] = {
	[0 ... AWB_CT_NUM - 1] = { [0 ... AWB_LV_NUM - 1] = 100 },
};

u16 AwbDefaultGainPercent[AWB_CT_NUM][AWB_LV_NUM];

u16 AwbPreferenceRGain[AWB_CT_NUM][AWB_LV_NUM] = {
	[0 ... AWB_CT_NUM - 1] = { [0 ... AWB_LV_NUM - 1] = 100 },
};

u16 AwbPreferenceBGain[AWB_CT_NUM][AWB_LV_NUM] = {
	[0 ... AWB_CT_NUM - 1] = { [0 ... AWB_LV_NUM - 1] = 100 },
};

u16 AwbWpWeight[AWB_CT_NUM] = { 100, 100, 100, 100, 100, 100, 100, 100, 100, 100 };

AWB_LIGHT_AREA AwbLightAreaTotal[AWB_CT_NUM] = {
	{ 30, 104, 30, 94, 42, 94, 42, 104 },
	{ 34, 94, 34, 82, 48, 82, 48, 94 },
	{ 38, 82, 38, 72, 54, 72, 54, 82 },
	{ 46, 72, 46, 60, 65, 60, 65, 72 },
	{ 52, 60, 52, 47, 75, 47, 75, 60 },
	{ 65, 47, 65, 35, 90, 35, 90, 47 },
	{ 90, 45, 90, 33, 108, 33, 108, 45 },
	{ 108, 39, 108, 28, 136, 28, 136, 39 },
	{ 136, 37, 136, 26, 140, 26, 140, 37 },
	{ 140, 36, 140, 25, 144, 25, 144, 36 },
};

AWB_CT_CURVE AwbCaliCtCurve[AWB_CT_NUM];

AWB_CT_CURVE AwbCtCurve[AWB_CT_NUM] = {
	{ 10000, 2275, 1024, 1024, 1329 },
	{ 9000, 2275, 1024, 1024, 1329 },
	{ 8000, 2275, 1024, 1024, 1329 },
	{ 6500, 1530, 1024, 1024, 1864 },
	{ 5000, 1277, 1024, 1024, 2242 },
	{ 4000, 1075, 1024, 1024, 2576 },
	{ 3000, 773, 1024, 1024, 3261 },
	{ 2300, 700, 1024, 1024, 3300 },
	{ 1500, 700, 1024, 1024, 3300 },
	{ 1000, 700, 1024, 1024, 3300 },
};

AWB_LIGHT_AREA AwbLightUserArea[AWB_USER_NUM] = {
	{ 1, 1, 1, 1, 1, 1, 1, 1 },
	{ 1, 1, 1, 1, 1, 1, 1, 1 },
	{ 1, 1, 1, 1, 1, 1, 1, 1 },
	{ 1, 1, 1, 1, 1, 1, 1, 1 },
};

AWB_LIGHT_USER AwbLightUserParam[AWB_USER_NUM];

AWB_PURECOLOR_CFG AwbPureColorCfg[AWB_SPECIAL_TOTAL] = {
	{ 0, 20, 100, 0, 255, 0, 170, 3, 255, 255, 255, 0 },
	{ 0, 20, 100, 0, 255, 0, 170, 3, 255, 255, 255, 0 },
	{ 0, 0, 100, 0, 255, 0, 170, 3, 255, 255, 255, 0 },
	{ 0, 6, 100, 0, 255, 0, 170, 3, 255, 255, 255, 0 },
	{ 0, 10, 360, 0, 255, 0, 170, 4, 3, 255, 255, 0 },
	{ 0, 0, 0, 0, 255, 0, 170, 3, 255, 255, 255, 0 },
	{ 0, 0, 0, 0, 255, 0, 170, 3, 255, 255, 255, 0 },
	{ 0, 0, 0, 0, 255, 0, 170, 3, 255, 255, 255, 0 },
};

void allocate_2dmem(u16 ***arr, int m, int n)
{
	int i;

	*arr = IspSysMalloc(n * sizeof(u16 *));
	for (i = 0; i < n; i++)
		(*arr)[i] = IspSysMalloc(m * sizeof(u16));
}

void deallocate_2dmem(u16 ***arr, int n)
{
	int i;

	for (i = 0; i < n; i++)
		IspSysFree((*arr)[i]);
	IspSysFree(*arr);
}

int pAWB_SetWin_Test(u32 img_width, u32 img_height, u32 blkvalidX, u32 blkvalidY)
{
	u32 blkNumX, blkNumY;
	u32 blksizeX, blksizeY;
	u32 div_1, div_2;
	u32 pixnumRB, pixnumG;
	s32 startX, startY;

	blksizeX = img_width / AWB_STATIS_W;
	blksizeY = img_height / AWB_STATIS_H;
	startX = (img_width % AWB_STATIS_W) >> 1;
	startY = (img_height % AWB_STATIS_H) >> 1;

	blkNumX = blkvalidX < 4 ? 4 : MIN(blkvalidX, blksizeX) & ~1;
	blkNumY = blkvalidY < 2 ? 2 : MIN(blkvalidY, blksizeY) & ~1;

	pixnumRB = (blkNumX * blkNumY) >> 2;
	pixnumG = (blkNumX * blkNumY) >> 1;
	div_1 = 0x10000 / pixnumRB - 1;
	div_2 = 0x10000 / pixnumG - 1;

	ISP_VERBOSE("[%s] imgX=%d,imgY=%d, sx=%d,sy=%d,blkX=%d,blkY=%d,validX=%d,validY=%d, div_a=%d,div_b=%d,div_c=%d,div_d=%d,div_e=%d,div_f=%d\n",
		    __FUNCTION__, (int)img_width, (int)img_height, (int)startX, (int)startY, (int)blksizeX, (int)blksizeY,
		    (int)blkNumX, (int)blkNumY, (int)div_1, (int)div_2, (int)div_1, (int)div_1, (int)div_2, (int)div_1);
	return 0;
}

static inline long long int pAWB_Profiling(u8 nIndex, char *pItemName)
{
	static struct timespec ts[2];
	long long int time_diff = 0;

	clock_gettime(CLOCK_REALTIME, &ts[nIndex]);
	if (nIndex == 1) {
		time_diff = ((long long int)ts[1].tv_sec * 1000000 + ts[1].tv_nsec / 1000) -
			    ((long long int)ts[0].tv_sec * 1000000 + ts[0].tv_nsec / 1000);
		ISP_VERBOSE("[%s] --%s-- USec:%lld\n", __FUNCTION__, pItemName, time_diff);
	}
	return time_diff;
}

static int pAWB_ApplyGain(cam_awb_handle_t *handle)
{
	IQ_WBG_CFG wbg_cfg;
	MS_U32 r_gain, b_gain, g_gain;
	MS_U32 ratio;

	wbg_cfg.dither = handle->sGainConfig.uDither;
	wbg_cfg.before_denoise = handle->sGainConfig.uBeforeNoise;

	r_gain = handle->sApplyGain.Rgain;
	b_gain = handle->sApplyGain.Bgain;
	g_gain = 1024;
	if (r_gain < 1024 && r_gain < b_gain) {
		ratio = 0x100000 / (r_gain + 1);
		r_gain = 1024;
		g_gain = ratio;
		b_gain = (b_gain * ratio) >> 10;
	} else if (b_gain < 1024 && b_gain < r_gain) {
		ratio = 0x100000 / (b_gain + 1);
		b_gain = 1024;
		g_gain = ratio;
		r_gain = (r_gain * ratio) >> 10;
	}

	wbg_cfg.r_offset = 0;
	wbg_cfg.r_gain = r_gain;
	wbg_cfg.b_offset = 0;
	wbg_cfg.b_gain = b_gain;
	wbg_cfg.gr_offset = 0;
	wbg_cfg.gb_offset = 0;
	wbg_cfg.gr_gain = g_gain;
	wbg_cfg.gb_gain = g_gain;

	handle->sCurIspGain.Rgain = CLIP_GAIN(r_gain);
	handle->sCurIspGain.Grgain = CLIP_GAIN(g_gain);
	handle->sCurIspGain.Gbgain = CLIP_GAIN(g_gain);
	handle->sCurIspGain.Bgain = CLIP_GAIN(b_gain);

	if (handle->uDbgApi == 2) {
		if (handle->u4SyncFrameCnt % 100 < 5)
			ISP_LOG("[AWB AplyGain]: Rgain=%d,Grgain=%d,Gbgain=%d,Bgain=%d\n",
				(int)handle->sCurIspGain.Rgain, (int)handle->sCurIspGain.Grgain,
				(int)handle->sCurIspGain.Gbgain, (int)handle->sCurIspGain.Bgain);
	}
	handle->isp_hal->pHal_IQ_WBG_Cfg(handle->isp_hal, wbg_cfg);
	return 0;
}

static int pAWB_SetAllGain(cam_awb_handle_t *handle, MWB_GAIN sAwbGain)
{
	IQ_WBG_CFG wbg_cfg;

	if (sAwbGain.u2Rgain > AWB_GAIN_MAX || sAwbGain.u2Grgain > AWB_GAIN_MAX || sAwbGain.u2Bgain > AWB_GAIN_MAX ||
	    sAwbGain.u2Gbgain > AWB_GAIN_MAX) {
		ISP_ERR("[%s] Gain out of range\n", __FUNCTION__);
		return -1;
	}

	wbg_cfg.dither = handle->sGainConfig.uDither;
	wbg_cfg.before_denoise = handle->sGainConfig.uBeforeNoise;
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

	handle->isp_hal->pHal_IQ_WBG_Cfg(handle->isp_hal, wbg_cfg);

	if (handle->uDbgApi == 2)
		ISP_LOG("[AWB IspAllGain]: Rgain=%d,Grgain=%d,Gbgain=%d,Bgain=%d\n",
			(int)handle->sCurIspGain.Rgain, (int)handle->sCurIspGain.Grgain,
			(int)handle->sCurIspGain.Gbgain, (int)handle->sCurIspGain.Bgain);
	return 0;
}

static inline int pAWB_InitIspParam(cam_awb_handle_t *handle)
{
	handle->isp_hal->pHal_IQEnable(handle->isp_hal, IQ_WBG, 1);
	handle->isp_hal->pHal_AEAWB_StatsEnable(handle->isp_hal, TRUE);
	return 0;
}

static inline void pAWB_InitGain(cam_awb_handle_t *handle)
{
	u32 r_gain, g_gain, b_gain;
	int i;

	handle->uRefWPInd = AWB_CT_6500K;

	r_gain = handle->pCtCurve[AWB_CT_6500K].Rgain;
	g_gain = 1024;
	b_gain = handle->pCtCurve[AWB_CT_6500K].Bgain;

	handle->sCurGain.Rgain = r_gain;
	handle->sCurGain.Ggain = g_gain;
	handle->sCurGain.Bgain = b_gain;

	handle->sApplyGain.Rgain = r_gain;
	handle->sApplyGain.Ggain = g_gain;
	handle->sApplyGain.Bgain = b_gain;

	handle->sCTGain.Rgain = r_gain;
	handle->sCTGain.Ggain = g_gain;
	handle->sCTGain.Bgain = b_gain;

	for (i = 0; i < AWB_GAIN_TYPE_NUM; i++) {
		handle->asLightGain[i].Rgain = r_gain;
		handle->asLightGain[i].Bgain = b_gain;
	}
	for (i = 0; i < 8; i++) {
		handle->asPreGain[i].u4Confidence = 0;
		handle->asPreGain[i].u4FrameCnt = 0;
		handle->asPreGain[i].Rgain = r_gain;
		handle->asPreGain[i].Bgain = b_gain;
	}
	pAWB_ApplyGain(handle);
}

static int pAWB_InitParameters(cam_awb_handle_t *handle)
{
	int i;

	handle->u2StatisBlkValidX = 4;
	handle->u2StatisBlkValidY = 2;
	handle->u2StatisBlkValidLowLuxX = 10;
	handle->u2StatisBlkValidLowLuxY = 8;

	handle->uLightNum = AWB_CT_NUM;
	handle->uLightStart = AWB_CT_HIGH_3;
	handle->uLightEnd = AWB_CT_2300K;
	handle->u2LumMax = 224;
	handle->u2LumMin = 4;

	handle->eAwbOpMode = AWB_OP_NORMAL;
	handle->eAwbState = AWB_SM_START;
	handle->eAwbStateCurrent = AWB_SM_START;
	handle->eAwbSceneMode = AWB_SCENE_DAYLIGHT;
	handle->eAwbAlgMode = AWB_ALG_DEFAULT;
	handle->eAwbCtrlMode = AWB_CONTROL_AUTO;

	handle->sGainConfig.uBeforeNoise = 0;
	handle->sGainConfig.uDither = 0;

	handle->IsStable = 0;
	handle->u2CountThd = 50;
	handle->u2CnvgThd = 64;
	handle->u2CnvgOutThd = 96;
	handle->u2Speed = 30;
	handle->uMixThirdThd = 20;
	handle->u2LowLuxThd = 20;
	handle->bEnableAvgRGB = FALSE;
	handle->bForceUpdate = FALSE;

	handle->u4TotalCount = AWB_STATIS_W * AWB_STATIS_H;
	handle->u4FrameCntDiffThd = 20;

	handle->pLightArea = AwbLightAreaTotal;
	handle->pSpecialArea = AwbSpecialArea;
	handle->pPresetGain = AwbLightGain;
	handle->pCtCurve = AwbCtCurve;
	handle->u2ColorTemp = handle->pCtCurve[AWB_CT_6500K].ColorTemp;
	handle->u2CaliLightNum = 0;

	for (i = 0; i < AWB_CT_NUM; i++)
		handle->u4ChkWpWeight[i] = 0;

	handle->bDoInitFrameCnt = TRUE;
	handle->uDoFastAWBThr = 30;
	handle->bDebugInfoShow = FALSE;

	handle->IsIROff = TRUE;
	handle->bCheckIROff = FALSE;
	handle->u2IROffYmin = 10;
	handle->u4IROffCount = 0;
	handle->u4IROffTotalCount = 0;
	handle->u2IROffRatio = 1280;
	handle->u2IROffCountThd = 80;
	handle->u2IROffStableCnt = 0;
	handle->u2IROffStableThd = 10;

	handle->u2SubSampleX = 2;
	handle->u2SubSampleY = 1;

	handle->u2LtCoordXMax = AWB_AREA_MAX;
	handle->u2LtCoordYMax = AWB_AREA_MAX;

	handle->u2StatisW = AWB_STATIS_W;
	handle->u2StatisH = AWB_STATIS_H;

	handle->bEnableUserArea = FALSE;
	for (i = 0; i < AWB_USER_NUM; i++) {
		handle->sUserArea[i].u2WhiteRgain = 1024;
		handle->sUserArea[i].u2WhiteBgain = 1024;
		handle->sUserArea[i].u2LvValue = 0;
		handle->sUserArea[i].uAreaSize = 1;
		handle->sUserArea[i].bExclude = TRUE;
	}

	handle->eAwbApiState = AWB_API_STATE_NORMAL;
	handle->eAwbApiMode = AWB_API_MODE_AUTO;
	handle->sMwbAttr.u2Rgain = 1024;
	handle->sMwbAttr.u2Grgain = 1024;
	handle->sMwbAttr.u2Gbgain = 1024;
	handle->sMwbAttr.u2Bgain = 1024;

	handle->uRGStrength = 128;
	handle->uBGStrength = 128;

	handle->bWpWeightEnable = FALSE;

	handle->sCtLimitAttr.bEnable = FALSE;
	handle->sCtLimitAttr.eOpType = AWB_CT_LIMIT_AUTO;
	handle->sCtLimitAttr.u2HighRgLimit = AWB_GAIN_MAX;
	handle->sCtLimitAttr.u2HighBgLimit = 0;
	handle->sCtLimitAttr.u2LowRgLimit = 0;
	handle->sCtLimitAttr.u2LowBgLimit = AWB_GAIN_MAX;
	handle->u2HighCT = 10000;
	handle->u2LowCT = 1000;
	handle->u2ColorTempUnit = 100;

	handle->u2AreaXMax = AWB_AREA_MAX;
	handle->u2AreaXMin = 0;
	handle->u2AreaYMax = AWB_AREA_MAX;
	handle->u2AreaYMin = 0;

	handle->u2AreaSizeMax = 32;
	handle->uAreaScaleMax = 16;
	handle->uAreaScale = 0;

	memset(&handle->sExtraAttr, 0, sizeof(handle->sExtraAttr));

	handle->pAWB_GetParamFromCfg(handle);

	handle->sCalibGlobalAttr.u2RefColorTemp = handle->pCtCurve[AWB_CT_6500K].ColorTemp;
	handle->sCalibGlobalAttr.Rgain = handle->pCtCurve[AWB_CT_6500K].Rgain;
	handle->sCalibGlobalAttr.Bgain = handle->pCtCurve[AWB_CT_6500K].Bgain;

	handle->pAWB_GetCTCalibParam(handle, &handle->sCtCalibAttr);

	pAWB_InitIspParam(handle);
	pAWB_InitGain(handle);

	handle->u4ProcessFrameCount = 0;
	handle->u4IntervalFrameCount = 1;
	return 0;
}

static inline s32 pAWB_GetAreaOffset(cam_awb_handle_t *handle, s32 PArea, s32 PDefault, s32 PCali, s32 Ratio)
{
	s32 PTarget;

	if (PArea > PDefault)
		PTarget = PCali + (PArea - PDefault) * Ratio / 100;
	else
		PTarget = PCali - (PDefault - PArea) * Ratio / 100;
	return PTarget;
}

static s32 pAWB_CaliLightArea(cam_awb_handle_t *handle, AWB_LIGHT_AREA *pCaliLightArea, s32 DefaultRG_H, s32 DefaultBG_H,
			      s32 CaliRG_H, s32 CaliBG_H, s32 X_Ratio, s32 Y_Ratio)
{
	pCaliLightArea->P0_X = pAWB_GetAreaOffset(handle, pCaliLightArea->P0_X, DefaultRG_H, CaliRG_H, X_Ratio);
	if (pCaliLightArea->P0_X <= 1)
		return -1;
	pCaliLightArea->P0_Y = pAWB_GetAreaOffset(handle, pCaliLightArea->P0_Y, DefaultBG_H, CaliBG_H, Y_Ratio);
	if (pCaliLightArea->P0_Y <= 1)
		return -1;
	pCaliLightArea->P1_X = pAWB_GetAreaOffset(handle, pCaliLightArea->P1_X, DefaultRG_H, CaliRG_H, X_Ratio);
	if (pCaliLightArea->P1_X <= 1)
		return -1;
	pCaliLightArea->P1_Y = pAWB_GetAreaOffset(handle, pCaliLightArea->P1_Y, DefaultBG_H, CaliBG_H, Y_Ratio);
	if (pCaliLightArea->P1_Y <= 1)
		return -1;
	pCaliLightArea->P2_X = pAWB_GetAreaOffset(handle, pCaliLightArea->P2_X, DefaultRG_H, CaliRG_H, X_Ratio);
	if (pCaliLightArea->P2_X <= 1)
		return -1;
	pCaliLightArea->P2_Y = pAWB_GetAreaOffset(handle, pCaliLightArea->P2_Y, DefaultBG_H, CaliBG_H, Y_Ratio);
	if (pCaliLightArea->P2_Y <= 1)
		return -1;
	pCaliLightArea->P3_X = pAWB_GetAreaOffset(handle, pCaliLightArea->P3_X, DefaultRG_H, CaliRG_H, X_Ratio);
	if (pCaliLightArea->P3_X <= 1)
		return -1;
	pCaliLightArea->P3_Y = pAWB_GetAreaOffset(handle, pCaliLightArea->P3_Y, DefaultBG_H, CaliBG_H, Y_Ratio);
	if (pCaliLightArea->P3_Y <= 1)
		return -1;
	return 0;
}

static inline bool pAWB_LightAreaValid(const AWB_LIGHT_AREA *area)
{
	return area->P0_X > 1 && area->P0_Y > 1 && area->P1_X > 1 && area->P1_Y > 1 &&
	       area->P2_X > 1 && area->P2_Y > 1 && area->P3_X > 1 && area->P3_Y > 1;
}

/* Gains of the middle of each light area */
static inline void pAWB_CurveFromArea(cam_awb_handle_t *handle, const AWB_LIGHT_AREA *area)
{
	u32 nRgain, nBgain;
	int i;

	for (i = 0; i < AWB_CT_NUM; i++) {
		nRgain = 102400 * 2 / (area[i].P0_X + area[i].P3_X);
		nBgain = 102400 * 2 / (area[i].P0_Y + area[i].P1_Y);
		handle->pCtCurve[i].Rgain = nRgain;
		handle->pCtCurve[i].Bgain = nBgain;
	}
}

static int pAWB_InitCaliParam(cam_awb_handle_t *handle, bool bLock)
{
	u16 i;
	s32 X_Ratio = 100, Y_Ratio = 100;
	s32 CaliRG_H, CaliBG_H;
	s32 DefaultRG_H, DefaultBG_H;
	s32 CaliRG_L, CaliBG_L;
	s32 DefaultRG_L, DefaultBG_L;
	int nReturn = 0;
	AWB_LIGHT_AREA pCaliLightArea[AWB_CT_NUM];
	AWB_LIGHT_AREA pCaliSpecialArea[AWB_SPECIAL_TOTAL];

	if (handle->u2CaliLightNum != 1 && handle->u2CaliLightNum != 2)
		return -1;

	CaliRG_H = 102400 / handle->asCaliGain[1].Rgain;
	CaliBG_H = 102400 / handle->asCaliGain[1].Bgain;
	DefaultRG_H = 102400 / handle->asCaliGain[0].Rgain;
	DefaultBG_H = 102400 / handle->asCaliGain[0].Bgain;

	CaliRG_L = 102400 / handle->asCaliGain[3].Rgain;
	CaliBG_L = 102400 / handle->asCaliGain[3].Bgain;
	DefaultRG_L = 102400 / handle->asCaliGain[2].Rgain;
	DefaultBG_L = 102400 / handle->asCaliGain[2].Bgain;

	if (handle->u2CaliLightNum == 2 && DefaultRG_L != DefaultRG_H && DefaultBG_H != DefaultBG_L) {
		X_Ratio = (CaliRG_L - CaliRG_H) * 100 / (DefaultRG_L - DefaultRG_H);
		Y_Ratio = (CaliBG_H - CaliBG_L) * 100 / (DefaultBG_H - DefaultBG_L);
	}

	memcpy(pCaliLightArea, AwbLightAreaTotal, handle->uLightNum * sizeof(AWB_LIGHT_AREA));
	for (i = 0; i < handle->uLightNum; i++) {
		if (pAWB_LightAreaValid(&AwbLightAreaTotal[i])) {
			nReturn = pAWB_CaliLightArea(handle, &pCaliLightArea[i], DefaultRG_H, DefaultBG_H, CaliRG_H, CaliBG_H,
						     X_Ratio, Y_Ratio);
			if (nReturn == -1)
				return nReturn;
		}
	}
	if (nReturn != 0)
		return nReturn;

	memcpy(AwbCaliLightArea, pCaliLightArea, handle->uLightNum * sizeof(AWB_LIGHT_AREA));
	memcpy(pCaliSpecialArea, AwbSpecialArea, sizeof(pCaliSpecialArea));
	for (i = 0; i < AWB_SPECIAL_NUM; i++) {
		if (pAWB_LightAreaValid(&AwbSpecialArea[i])) {
			nReturn = pAWB_CaliLightArea(handle, &pCaliSpecialArea[i], DefaultRG_H, DefaultBG_H, CaliRG_H, CaliBG_H,
						     X_Ratio, Y_Ratio);
			if (nReturn == -1)
				return nReturn;
		}
	}
	if (nReturn != 0)
		return nReturn;

	memcpy(AwbCaliSpecialArea, pCaliSpecialArea, sizeof(pCaliSpecialArea));
	for (i = 0; i < 9; i++) {
		AwbCaliLightGain[i].Rgain = handle->asCaliGain[1].Rgain * AwbLightGain[i].Rgain / handle->asCaliGain[0].Rgain;
		AwbCaliLightGain[i].Bgain = handle->asCaliGain[1].Bgain * AwbLightGain[i].Bgain / handle->asCaliGain[0].Bgain;
	}

	if (bLock)
		pthread_mutex_lock(&handle->CmdMutex);
	handle->pLightArea = AwbCaliLightArea;
	handle->pSpecialArea = AwbCaliSpecialArea;
	handle->pPresetGain = AwbCaliLightGain;
	pAWB_CurveFromArea(handle, AwbCaliLightArea);
	if (bLock)
		pthread_mutex_unlock(&handle->CmdMutex);
	return nReturn;
}

static int pAWB_CalcSumGain(cam_awb_handle_t *handle)
{
	u64 SumR = 0, SumG = 0, SumB = 0;
	u32 i;
	u32 RGain, BGain;

	for (i = 0; i < AWB_STATIS_W * AWB_STATIS_H; i++) {
		if (AwbIspStatis[i].uAvgR < handle->u2LumMax && AwbIspStatis[i].uAvgR > handle->u2LumMin &&
		    AwbIspStatis[i].uAvgG < handle->u2LumMax && AwbIspStatis[i].uAvgG > handle->u2LumMin &&
		    AwbIspStatis[i].uAvgB < handle->u2LumMax && AwbIspStatis[i].uAvgB > handle->u2LumMin) {
			SumR += AwbIspStatis[i].uAvgR;
			SumG += AwbIspStatis[i].uAvgG;
			SumB += AwbIspStatis[i].uAvgB;
		}
	}
	if (SumR == 0)
		SumR = 1;
	if (SumB == 0)
		SumB = 1;
	if (SumG == 0)
		SumG = 1;

	RGain = (SumG << 10) / SumR;
	BGain = (SumG << 10) / SumB;

	handle->sCurGain.Rgain = RGain;
	handle->sCurGain.Bgain = BGain;
	handle->sApplyGain.Rgain = RGain;
	handle->sApplyGain.Bgain = BGain;

	pAWB_ApplyGain(handle);
	return 0;
}

static inline int pAWB_GetColorTempIndex(cam_awb_handle_t *handle, u16 color_temp)
{
	int i;
	int ct_index = handle->uLightNum;

	for (i = 0; i < handle->uLightNum; i++) {
		if (color_temp >= handle->pCtCurve[i].ColorTemp) {
			ct_index = i;
			break;
		}
	}
	return ct_index;
}

static inline int pAWB_RBgainToXY(cam_awb_handle_t *handle, u16 nRgain, u16 nBgain, s32 *x, s32 *y)
{
	*x = 102400 / nRgain;
	*y = 102400 / nBgain;
	return 0;
}

/* The left side goes from P0 to P1, the right side from P2 to P3 */
static inline bool pAWB_InLightArea(const AWB_LIGHT_AREA *area, int x, int y)
{
	int ratio;
	int bound;

	if (area->P0_X == area->P1_X) {
		if (x < area->P0_X)
			return FALSE;
	} else if (area->P1_Y != area->P0_Y) {
		ratio = (area->P1_X - area->P0_X) * 1024 / (area->P1_Y - area->P0_Y);
		bound = area->P0_X + (y - area->P0_Y) * ratio / 1024;
		if (x < bound)
			return FALSE;
	}

	if (area->P2_X == area->P3_X) {
		if (x > area->P2_X)
			return FALSE;
	} else if (area->P3_Y != area->P2_Y) {
		ratio = (area->P3_X - area->P2_X) * 1024 / (area->P3_Y - area->P2_Y);
		bound = area->P2_X + (y - area->P2_Y) * ratio / 1024;
		if (x > bound)
			return FALSE;
	}
	return y >= area->P1_Y && y <= area->P0_Y;
}

static int pAWB_GetLightAera(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, u32 lightnum, int x, int y)
{
	u32 index;

	for (index = 0; index < lightnum; index++) {
		if (pAWB_InLightArea(&plightarea[index], x, y))
			return index;
	}
	return lightnum;
}

/* Same as pAWB_GetLightAera, for the light areas in use and within the colour temperature limit */
static inline int pAWB_GetLightAreaExt(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, u32 lightnum, int x, int y)
{
	int index;

	if (handle->sCtLimitAttr.bEnable && handle->sCtLimitAttr.eOpType == AWB_CT_LIMIT_AUTO) {
		if (x > handle->u2AreaXMax || x < handle->u2AreaXMin || y > handle->u2AreaYMax || y < handle->u2AreaYMin)
			return lightnum;
	}
	for (index = handle->uLightStart; index <= handle->uLightEnd; index++) {
		if (pAWB_InLightArea(&plightarea[index], x, y))
			return index;
	}
	return lightnum;
}

static inline int pAWB_GetLightAeraUser(cam_awb_handle_t *handle, int x, int y, u8 *nLightIdx, bool *bExclude)
{
	int i;

	for (i = 0; i < AWB_USER_NUM; i++) {
		if (pAWB_InLightArea(&AwbLightUserArea[i], x, y)) {
			*nLightIdx = i;
			*bExclude = AwbLightUserParam[i].bExclude;
			return i;
		}
	}
	return AWB_USER_NUM;
}

static inline int pAWB_CheckIRoff(cam_awb_handle_t *handle)
{
	int x, y;
	int ss_cnt;
	u32 acc_r, acc_g, acc_b;
	u32 max_acc, min_acc;

	if (!handle->bCheckIROff)
		return 0;

	handle->u4IROffCount = 0;
	handle->u4IROffTotalCount = 0;
	for (y = 0; y < AWB_STATIS_H; y++) {
		for (x = 0; x < AWB_STATIS_W; x++) {
			acc_r = AwbIspStatis[y * AWB_STATIS_W + x].uAvgR;
			acc_g = AwbIspStatis[y * AWB_STATIS_W + x].uAvgG;
			acc_b = AwbIspStatis[y * AWB_STATIS_W + x].uAvgB;
			max_acc = MAX(MAX(acc_r, acc_g), acc_b);
			min_acc = MIN(MIN(acc_r, acc_g), acc_b);
			if (min_acc == 0)
				min_acc = 1;
			if (acc_g >= handle->u2IROffYmin && (max_acc << 10) / min_acc > handle->u2IROffRatio)
				handle->u4IROffCount++;
		}
	}

	ss_cnt = handle->u2IROffCountThd * (AWB_STATIS_W * AWB_STATIS_H) / 100;
	if (handle->u4IROffCount > (u32)ss_cnt)
		handle->u2IROffStableCnt++;
	else
		handle->u2IROffStableCnt = 0;

	if (handle->u2IROffStableCnt >= handle->u2IROffStableThd) {
		handle->u2IROffStableCnt = handle->u2IROffStableThd;
		handle->IsIROff = TRUE;
	} else {
		handle->IsIROff = FALSE;
	}

	handle->pAWB_GetDebugLevel(handle);
	if (handle->uDbgLevel == 4)
		ISP_VERBOSE("[AWB_IR_%d] %d,%d,%d,%d,%d,%d\n", (int)handle->u4SyncFrameCnt, (int)handle->u4LvValue,
			    handle->u2IROffStableCnt, handle->u2IROffStableThd, (int)handle->u4IROffCount, ss_cnt,
			    handle->IsIROff);
	return 0;
}

static inline bool pAWB_PixelValid(cam_awb_handle_t *handle, const ISP_AWB_AVGS *pixel)
{
	return pixel->uAvgR < handle->u2LumMax && pixel->uAvgR > handle->u2LumMin &&
	       pixel->uAvgG < handle->u2LumMax && pixel->uAvgG > handle->u2LumMin &&
	       pixel->uAvgB < handle->u2LumMax && pixel->uAvgB > handle->u2LumMin;
}

static inline void pAWB_AddPixel(AWB_LIGHT_COUNT *count, const ISP_AWB_AVGS *pixel)
{
	count->u4Count++;
	count->u4AvgR += pixel->uAvgR;
	count->u4AvgG += pixel->uAvgG;
	count->u4AvgB += pixel->uAvgB;
}

static int pAWB_GetStatistics(cam_awb_handle_t *handle)
{
	int x, y;
	int index = 0;
	int offset_y = (handle->u2SubSampleY - 1) * AWB_STATIS_W;
	u32 rg_ratio, bg_ratio;
	u32 lightsource;

	memset(handle->sLightCount, 0, sizeof(handle->sLightCount));
	memset(handle->sSpecialCount, 0, sizeof(handle->sSpecialCount));
	handle->u4NoFoundCount = 0;
	handle->u4TotalCount = 0;
	handle->u4IROffCount = 0;
	handle->u4IROffTotalCount = 0;

	for (y = 0; y < AWB_STATIS_H; y += handle->u2SubSampleY) {
		for (x = 0; x < AWB_STATIS_W; x += handle->u2SubSampleX) {
			if (pAWB_PixelValid(handle, &AwbIspStatis[index])) {
				rg_ratio = AwbIspStatis[index].uAvgR * 100 / AwbIspStatis[index].uAvgG;
				bg_ratio = AwbIspStatis[index].uAvgB * 100 / AwbIspStatis[index].uAvgG;

				lightsource = pAWB_GetLightAera(handle, handle->pLightArea, handle->uLightNum, rg_ratio, bg_ratio);
				if (lightsource < handle->uLightNum) {
					pAWB_AddPixel(&handle->sLightCount[lightsource], &AwbIspStatis[index]);
				} else {
					lightsource = pAWB_GetLightAera(handle, handle->pSpecialArea, AWB_SPECIAL_NUM, rg_ratio, bg_ratio);
					if (lightsource < AWB_SPECIAL_NUM)
						pAWB_AddPixel(&handle->sSpecialCount[lightsource], &AwbIspStatis[index]);
					else
						handle->u4NoFoundCount++;
				}
				handle->u4TotalCount++;
			}
			index += handle->u2SubSampleX;
		}
		index += offset_y;
	}
	return 0;
}

static inline int pAWB_GetStatisticsExt(cam_awb_handle_t *handle)
{
	int x, y;
	int index = 0;
	int offset_y = (handle->u2SubSampleY - 1) * AWB_STATIS_W;
	u32 rg_ratio, bg_ratio;
	u32 lightsource, special_index;
	u8 user_idx;
	bool bExclude;

	memset(handle->sLightCount, 0, sizeof(handle->sLightCount));
	memset(handle->sSpecialCount, 0, sizeof(handle->sSpecialCount));
	memset(handle->sUserCount, 0, sizeof(handle->sUserCount));
	handle->u4NoFoundCount = 0;
	handle->u4TotalCount = 0;
	handle->u4IROffCount = 0;
	handle->u4IROffTotalCount = 0;

	for (y = 0; y < AWB_STATIS_H; y += handle->u2SubSampleY) {
		for (x = 0; x < AWB_STATIS_W; x += handle->u2SubSampleX, index += handle->u2SubSampleX) {
			if (!pAWB_PixelValid(handle, &AwbIspStatis[index]))
				continue;

			rg_ratio = AwbIspStatis[index].uAvgR * 100 / AwbIspStatis[index].uAvgG;
			bg_ratio = AwbIspStatis[index].uAvgB * 100 / AwbIspStatis[index].uAvgG;
			AwbRGBGRatioStatis[index].u4rg_ratio = rg_ratio;
			AwbRGBGRatioStatis[index].u4bg_ratio = bg_ratio;

			if (handle->eAwbAlgMode == AWB_ALG_ADVANCE && handle->bEnableUserArea) {
				if (pAWB_GetLightAeraUser(handle, rg_ratio, bg_ratio, &user_idx, &bExclude) < AWB_USER_NUM) {
					if (bExclude)
						continue;
					pAWB_AddPixel(&handle->sUserCount[user_idx], &AwbIspStatis[index]);
				}
			}

			lightsource = pAWB_GetLightAreaExt(handle, handle->pLightArea, handle->uLightNum, rg_ratio, bg_ratio);
			if (lightsource < handle->uLightNum)
				pAWB_AddPixel(&handle->sLightCount[lightsource], &AwbIspStatis[index]);

			special_index = pAWB_GetLightAera(handle, handle->pSpecialArea, AWB_SPECIAL_NUM, rg_ratio, bg_ratio);
			if (special_index < AWB_SPECIAL_NUM)
				pAWB_AddPixel(&handle->sSpecialCount[special_index], &AwbIspStatis[index]);
			else if (lightsource >= AWB_CT_NUM)
				handle->u4NoFoundCount++;

			handle->u4TotalCount++;
		}
		index += offset_y;
	}
	return 0;
}

/* Weight at a brightness, between two entries of the table */
static int pAWB_GetLightWeight(cam_awb_handle_t *handle, u16 lightsouce, u32 lv, u16 *weight)
{
	u32 lv_index = lv / 10;
	u32 i;
	s32 pointnum;
	s32 weight1, weight2;
	s32 final_weight;
	u16 max_weight = 0;

	for (i = 0; i < AWB_LV_NUM; i++) {
		if (AwbLvWeight[lightsouce][i] > max_weight)
			max_weight = AwbLvWeight[lightsouce][i];
	}

	pointnum = lv - lv_index * 10;
	if (lv_index >= AWB_LV_NUM - 1) {
		*weight = AwbLvWeight[lightsouce][AWB_LV_NUM - 1];
	} else if (pointnum == 0) {
		*weight = AwbLvWeight[lightsouce][lv_index];
	} else {
		weight1 = AwbLvWeight[lightsouce][lv_index];
		weight2 = AwbLvWeight[lightsouce][lv_index + 1];
		final_weight = weight1 + (weight2 - weight1) * pointnum / 10;
		if (final_weight < 0) {
			*weight = 0;
			ISP_ERR("[%s] pointnum=%d, weight1=%d, weight2=%d, weight=%d\n", __FUNCTION__, (int)pointnum,
				(int)weight1, (int)weight2, (int)final_weight);
		} else if (final_weight > max_weight) {
			*weight = max_weight;
			ISP_ERR("[%s] pointnum=%d, weight1=%d, weight2=%d, weight=%d\n", __FUNCTION__, (int)pointnum,
				(int)weight1, (int)weight2, (int)final_weight);
		} else {
			*weight = final_weight;
		}
	}
	return 0;
}

static int pAWB_GetWeight(cam_awb_handle_t *handle, u16 *weight_table, u32 lv, u16 *weight)
{
	u32 lv_index = lv / 10;
	u32 i;
	s32 pointnum;
	s32 weight1, weight2;
	s32 final_weight;
	u16 max_weight = 0;

	for (i = 0; i < AWB_LV_NUM; i++) {
		if (weight_table[i] > max_weight)
			max_weight = weight_table[i];
	}

	pointnum = lv - lv_index * 10;
	if (lv_index >= AWB_LV_NUM - 1) {
		*weight = weight_table[AWB_LV_NUM - 1];
	} else if (pointnum == 0) {
		*weight = weight_table[lv_index];
	} else {
		weight1 = weight_table[lv_index];
		weight2 = weight_table[lv_index + 1];
		final_weight = weight1 + (weight2 - weight1) * pointnum / 10;
		if (final_weight < 0) {
			*weight = 0;
			ISP_ERR("[%s] pointnum=%d, weight1=%d, weight2=%d, weight=%d\n", __FUNCTION__, (int)pointnum,
				(int)weight1, (int)weight2, (int)final_weight);
		} else if (final_weight > max_weight) {
			*weight = max_weight;
			ISP_ERR("[%s] pointnum=%d, weight1=%d, weight2=%d, weight=%d\n", __FUNCTION__, (int)pointnum,
				(int)weight1, (int)weight2, (int)final_weight);
		} else {
			*weight = final_weight;
		}
	}
	return 0;
}

/* Moves the reference light to the one with the most white points once it has led for 30 frames */
static inline bool pAWB_CheckRefWhitePoint(cam_awb_handle_t *handle)
{
	u8 index;
	u8 MostWeightInd = handle->uLightNum;
	u32 RatioThd;
	static u32 nStableCnt;

	for (index = handle->uLightStart; index <= handle->uLightEnd; index++) {
		if (handle->sLightCount[index].u4Count < handle->u2CountThd) {
			handle->u4ChkWpWeight[index] = 0;
			continue;
		}
		handle->u4ChkWpWeight[index] = handle->sLightCount[index].u4Count * AwbWpWeight[index];
		if (MostWeightInd == handle->uLightNum ||
		    handle->u4ChkWpWeight[index] > handle->u4ChkWpWeight[MostWeightInd])
			MostWeightInd = index;
	}

	if (MostWeightInd == handle->uLightNum || handle->uRefWPInd == MostWeightInd) {
		nStableCnt = 0;
		return TRUE;
	}

	RatioThd = 800;
	if (MostWeightInd > AWB_CT_HIGH_3 && abs(MostWeightInd - handle->uRefWPInd) == 1)
		RatioThd = 100;

	if (handle->u4ChkWpWeight[MostWeightInd] * 100 / (handle->u4ChkWpWeight[handle->uRefWPInd] + 1) <= RatioThd) {
		nStableCnt = 0;
		return TRUE;
	}

	if (++nStableCnt > 30) {
		handle->uRefWPInd = MostWeightInd;
		for (index = 0; index < handle->uLightNum; index++) {
			if (index < handle->uLightStart || index > handle->uLightEnd)
				AwbDynamicCTWeight[1][index] = 10;
			else if (index == MostWeightInd)
				AwbDynamicCTWeight[1][index] = 200;
			else if (abs(index - MostWeightInd) == 1)
				AwbDynamicCTWeight[1][index] = 100;
			else if (abs(index - MostWeightInd) == 2)
				AwbDynamicCTWeight[1][index] = 20;
			else
				AwbDynamicCTWeight[1][index] = 10;
		}
		nStableCnt = 0;
	}
	return TRUE;
}

static inline u32 pAWB_GetSlowChange(cam_awb_handle_t *handle, u32 curr_gain, u32 final_gain)
{
	u32 change_gain = final_gain;

	if (handle->u2Speed < 100)
		change_gain = (final_gain * handle->u2Speed + curr_gain * (100 - handle->u2Speed)) / 100;
	return change_gain;
}

static inline u32 pAWB_GetSmoothBySpeed(cam_awb_handle_t *handle, u16 uSpeed, u32 curr_value, u32 final_value)
{
	u32 change_gain = final_value;

	if (uSpeed < 100)
		change_gain = (final_value * uSpeed + curr_value * (100 - uSpeed)) / 100;
	return change_gain;
}

static inline void pAWB_CalcAverage(AWB_LIGHT_COUNT *count, u32 empty)
{
	if (count->u4Count != 0) {
		count->u4AvgR /= count->u4Count;
		count->u4AvgG /= count->u4Count;
		count->u4AvgB /= count->u4Count;
	} else {
		count->u4AvgG = empty;
		count->u4AvgR = empty;
	}
}

/* The three lights with the largest weights, uLightNum where there is none */
static inline void pAWB_FindLights(cam_awb_handle_t *handle)
{
	u32 i;
	u32 num = handle->uLightNum;
	u32 first_light = num, second_light = num, third_light = num;
	const AWB_LIGHT_COUNT *count = handle->sLightCount;

	for (i = 0; i < num; i++) {
		if (count[i].u4Weight != 0 && (first_light >= num || count[i].u4Weight > count[first_light].u4Weight))
			first_light = i;
	}
	for (i = 0; i < num; i++) {
		if (count[i].u4Weight != 0 && i != first_light &&
		    (second_light >= num || count[i].u4Weight > count[second_light].u4Weight))
			second_light = i;
	}
	for (i = 0; i < num; i++) {
		if (count[i].u4Weight != 0 && i != first_light && i != second_light &&
		    (third_light >= num || count[i].u4Weight > count[third_light].u4Weight))
			third_light = i;
	}
	handle->uLightFirst = first_light;
	handle->uLightSecond = second_light;
	handle->uLightThird = third_light;
}

static inline bool pAWB_GetLightSource(cam_awb_handle_t *handle)
{
	u8 i;
	u16 lv_weight = 0;

	handle->uPreLightFirst = handle->uLightFirst;
	handle->uPreLightSecond = handle->uLightSecond;

	for (i = 0; i < handle->uLightNum; i++) {
		pAWB_CalcAverage(&handle->sLightCount[i], 1);
		if (handle->sLightCount[i].u4Count < handle->u2CountThd) {
			handle->sLightCount[i].u4Weight = 0;
		} else {
			pAWB_GetLightWeight(handle, i, handle->u4LvValue, &lv_weight);
			handle->sLightCount[i].u4Weight = handle->sLightCount[i].u4Count * lv_weight;
		}
	}
	pAWB_FindLights(handle);
	return TRUE;
}

static inline bool pAWB_GetLightSourceExt(cam_awb_handle_t *handle)
{
	u32 i;
	u16 lv_weight = 0;
	u16 change_weight;

	handle->uPreLightFirst = handle->uLightFirst;
	handle->uPreLightSecond = handle->uLightSecond;

	for (i = 0; i < handle->uLightNum; i++) {
		pAWB_CalcAverage(&handle->sLightCount[i], 1);
		if (handle->sLightCount[i].u4Count < handle->u2CountThd) {
			handle->sLightCount[i].u4Weight = 0;
		} else {
			pAWB_GetLightWeight(handle, i, handle->u4LvValue, &lv_weight);
			change_weight = pAWB_GetSmoothBySpeed(handle, handle->u2Speed, AwbDynamicCTWeight[0][i],
							      AwbDynamicCTWeight[1][i]);
			AwbDynamicCTWeight[0][i] = change_weight;
			handle->sLightCount[i].u4Weight = change_weight * (handle->sLightCount[i].u4Count * lv_weight) / 10000;
		}
	}
	pAWB_FindLights(handle);
	return TRUE;
}

static inline bool pAWB_UserAreaInUse(cam_awb_handle_t *handle)
{
	return handle->eAwbAlgMode == AWB_ALG_ADVANCE && handle->bEnableUserArea;
}

static inline bool pAWB_GetUserLight(cam_awb_handle_t *handle)
{
	u8 i;
	u8 first_light = AWB_USER_NUM;
	bool bEnable = FALSE;
	AWB_LIGHT_COUNT *count = handle->sUserCount;

	if (pAWB_UserAreaInUse(handle)) {
		for (i = 0; i < AWB_USER_NUM; i++) {
			if (!AwbLightUserParam[i].bEnable)
				continue;
			pAWB_CalcAverage(&count[i], 0);
			if (count[i].u4Count < handle->u2CountThd) {
				count[i].u4Weight = 0;
			} else {
				count[i].u4Weight = count[i].u4Count;
				bEnable = TRUE;
			}
		}
		if (bEnable) {
			for (i = 0; i < AWB_USER_NUM; i++) {
				if (count[i].u4Weight != 0 && (first_light == AWB_USER_NUM ||
							       count[i].u4Weight > count[first_light].u4Weight))
					first_light = i;
			}
		}
	}
	handle->uUserLightFirst = first_light;
	return bEnable;
}

static inline int pAWB_GetDaylightGain(cam_awb_handle_t *handle, u32 *rgain, u32 *bgain)
{
	*rgain = handle->pCtCurve[AWB_CT_6500K].Rgain;
	*bgain = handle->pCtCurve[AWB_CT_6500K].Bgain;
	return 0;
}

static inline void pAWB_SetLightGain(cam_awb_handle_t *handle, int type, u32 rgain, u32 bgain)
{
	handle->asLightGain[type].Rgain = rgain;
	handle->asLightGain[type].Bgain = bgain;
}

/* Mean of the first two lights, and of the third when it is the other neighbour of the first */
static inline void pAWB_GetLightGain(cam_awb_handle_t *handle, u32 *rgain, u32 *bgain)
{
	const AWB_LIGHT_COUNT *first = &handle->sLightCount[handle->uLightFirst];
	const AWB_LIGHT_COUNT *second = &handle->sLightCount[handle->uLightSecond];
	const AWB_LIGHT_COUNT *third = &handle->sLightCount[handle->uLightThird];
	int first_light = handle->uLightFirst;
	int second_light = handle->uLightSecond;
	int third_light = handle->uLightThird;
	u32 p1, p2;
	u32 total;
	u32 first_rgain, first_bgain;
	u32 second_rgain, second_bgain;
	u32 final_rgain, final_bgain;

	first_rgain = (first->u4AvgG << 10) / first->u4AvgR;
	first_bgain = (first->u4AvgG << 10) / first->u4AvgB;
	pAWB_SetLightGain(handle, AWB_GAIN_1, first_rgain, first_bgain);

	if (second_light < handle->uLightNum) {
		second_rgain = (second->u4AvgG << 10) / second->u4AvgR;
		second_bgain = (second->u4AvgG << 10) / second->u4AvgB;
	} else {
		second_rgain = first_rgain;
		second_bgain = first_bgain;
	}
	pAWB_SetLightGain(handle, AWB_GAIN_2, second_rgain, second_bgain);

	total = first->u4Weight + second->u4Weight;
	p1 = first->u4Weight * 100 / total;
	p2 = second->u4Weight * 100 / total;
	final_rgain = (p1 * first_rgain + p2 * second_rgain) / 100;
	final_bgain = (p1 * first_bgain + p2 * second_bgain) / 100;
	pAWB_SetLightGain(handle, AWB_GAIN_MIX_2, final_rgain, final_bgain);

	if (third_light < handle->uLightNum && third->u4Weight != 0 && second->u4Weight != 0 && first_light != 0 &&
	    first_light < handle->uLightNum - 1 &&
	    ((third_light == first_light + 1 && second_light == first_light - 1) ||
	     (third_light == first_light - 1 && second_light == first_light + 1)) &&
	    third->u4Weight * 100 / second->u4Weight > handle->uMixThirdThd) {
		p1 = total * 100 / (total + third->u4Weight);
		p2 = third->u4Weight * 100 / (total + third->u4Weight);
		final_rgain = (p1 * final_rgain + p2 * ((third->u4AvgG << 10) / third->u4AvgR)) / 100;
		final_bgain = (p1 * final_bgain + p2 * ((third->u4AvgG << 10) / third->u4AvgB)) / 100;
	}
	pAWB_SetLightGain(handle, AWB_GAIN_NORMAL, final_rgain, final_bgain);

	*rgain = final_rgain;
	*bgain = final_bgain;
}

static inline u32 pAWB_GetLightTotal(cam_awb_handle_t *handle)
{
	u32 light_cnt = handle->sLightCount[handle->uLightFirst].u4Count;

	if (handle->uLightSecond < handle->uLightNum)
		light_cnt += handle->sLightCount[handle->uLightSecond].u4Count;
	return light_cnt;
}

static inline void pAWB_SpcWeight(cam_awb_handle_t *handle, u16 light, u32 *spc_wight)
{
	u32 spc_cnt = handle->sSpecialCount[light].u4Count;

	*spc_wight = spc_cnt * 100 / (pAWB_GetLightTotal(handle) + spc_cnt + 1);
}

/* A large area of one colour: moves the gains towards the lights given for this colour */
static inline void pAWB_SpecialCompensateByIndex(cam_awb_handle_t *handle, u16 light, u32 *rgain, u32 *bgain,
						 u32 *colortemp)
{
	const AWB_PURECOLOR_CFG *cfg = &AwbPureColorCfg[light];
	const AWB_LIGHT_COUNT *count;
	u8 sp_index1 = cfg->u2TargetCT1;
	u8 sp_index2 = cfg->u2TargetCT2;
	u32 org_rgain = *rgain, org_bgain = *bgain, org_ct = *colortemp;
	u32 sp_rgain = org_rgain, sp_bgain = org_bgain, sp_ct = org_ct;
	u32 rgain_1 = org_rgain, bgain_1 = org_bgain, ct1 = org_ct;
	u32 rgain_2 = org_rgain, bgain_2 = org_bgain, ct2 = org_ct;
	u32 p1 = 0, p2 = 0;
	u32 spc_cnt = handle->sSpecialCount[light].u4Count;
	u32 total_cnt = pAWB_GetLightTotal(handle) + spc_cnt + 1;
	u32 spc_wight;

	if (spc_cnt * 100 / total_cnt <= cfg->u2Threshold)
		return;

	handle->u2SpecialCase = light;
	spc_wight = spc_cnt * cfg->u2Weight / total_cnt;

	if (sp_index1 < handle->uLightNum) {
		count = &handle->sLightCount[sp_index1];
		if (count->u4Weight > 10 && count->u4AvgR > 1 && count->u4AvgB > 1) {
			p1 = count->u4Weight;
			rgain_1 = (count->u4AvgG << 10) / count->u4AvgR;
			bgain_1 = (count->u4AvgG << 10) / count->u4AvgB;
			ct1 = handle->pCtCurve[sp_index1].ColorTemp;
		} else {
			p1 = 100;
			rgain_1 = handle->pCtCurve[sp_index1].Rgain;
			bgain_1 = handle->pCtCurve[sp_index1].Bgain;
		}
	}
	if (sp_index2 < handle->uLightNum) {
		count = &handle->sLightCount[sp_index2];
		if (count->u4Weight > 10 && count->u4AvgR > 1 && count->u4AvgB > 1) {
			p2 = count->u4Weight;
			rgain_2 = (count->u4AvgG << 10) / count->u4AvgR;
			bgain_2 = (count->u4AvgG << 10) / count->u4AvgB;
			ct2 = handle->pCtCurve[sp_index2].ColorTemp;
		}
	}
	if (p1 != 0 || p2 != 0) {
		sp_rgain = (p1 * rgain_1 + p2 * rgain_2) / (p1 + p2);
		sp_bgain = (p1 * bgain_1 + p2 * bgain_2) / (p1 + p2);
		sp_ct = (p1 * ct1 + p2 * ct2) / (p1 + p2);
	}

	spc_wight = MIN(spc_wight, 100);
	*rgain = (spc_wight * sp_rgain + (100 - spc_wight) * org_rgain) / 100;
	*bgain = (spc_wight * sp_bgain + (100 - spc_wight) * org_bgain) / 100;
	*colortemp = (spc_wight * sp_ct + (100 - spc_wight) * org_ct) / 100;
}

static inline void pAWB_SpecialCompensate(cam_awb_handle_t *handle, u32 *rgain, u32 *bgain, u32 *colortemp)
{
	s32 i;
	u32 spc_weight;
	u32 max_weight = 0;
	u32 max_index = AWB_SPECIAL_NUM;

	handle->u2SpecialCase = 0xff;
	for (i = 0; i < AWB_SPECIAL_NUM; i++) {
		if (AwbPureColorCfg[i].u2Enable == 1 &&
		    (handle->uLightFirst == AwbPureColorCfg[i].u2CTindx || handle->uLightSecond == AwbPureColorCfg[i].u2CTindx ||
		     handle->uLightFirst == AwbPureColorCfg[i].u2CTindx2 || handle->uLightSecond == AwbPureColorCfg[i].u2CTindx2)) {
			pAWB_SpcWeight(handle, i, &spc_weight);
			if (spc_weight > max_weight) {
				max_weight = spc_weight;
				max_index = i;
			}
		}
	}
	if (max_index != AWB_SPECIAL_NUM)
		pAWB_SpecialCompensateByIndex(handle, max_index, rgain, bgain, colortemp);
	pAWB_SetLightGain(handle, AWB_GAIN_COMP, *rgain, *bgain);
}

static inline void pAWB_MixDaylightGain(cam_awb_handle_t *handle, u32 default_rgain, u32 default_bgain, u32 *rgain, u32 *bgain)
{
	u16 first_weight, second_weight;

	pAWB_GetWeight(handle, AwbDefaultGainPercent[handle->uLightFirst], handle->u4LvValue, &first_weight);
	if (handle->uLightSecond < handle->uLightNum)
		pAWB_GetWeight(handle, AwbDefaultGainPercent[handle->uLightSecond], handle->u4LvValue, &second_weight);

	*rgain = (first_weight * default_rgain + (100 - first_weight) * *rgain) / 100;
	*bgain = (first_weight * default_bgain + (100 - first_weight) * *bgain) / 100;
	pAWB_SetLightGain(handle, AWB_GAIN_MIX_1, *rgain, *bgain);
}

static inline void pAWB_GetPreferenceGain(cam_awb_handle_t *handle, u32 *rgain, u32 *bgain)
{
	u16 first_weight = 0, second_weight = 0;

	pAWB_GetWeight(handle, AwbPreferenceRGain[handle->uLightFirst], handle->u4LvValue, &first_weight);
	if (handle->uLightSecond < handle->uLightNum)
		pAWB_GetWeight(handle, AwbPreferenceRGain[handle->uLightSecond], handle->u4LvValue, &second_weight);
	if (first_weight != 100)
		*rgain = *rgain * first_weight / 100;

	pAWB_GetWeight(handle, AwbPreferenceBGain[handle->uLightFirst], handle->u4LvValue, &first_weight);
	if (handle->uLightSecond < handle->uLightNum)
		pAWB_GetWeight(handle, AwbPreferenceBGain[handle->uLightSecond], handle->u4LvValue, &second_weight);
	if (first_weight != 100)
		*bgain = *bgain * first_weight / 100;
	pAWB_SetLightGain(handle, AWB_GAIN_PREFER_1, *rgain, *bgain);
}

static inline void pAWB_MixUserGain(cam_awb_handle_t *handle, u32 *rgain, u32 *bgain)
{
	const AWB_LIGHT_COUNT *user = &handle->sUserCount[handle->uUserLightFirst];
	u32 user_rgain, user_bgain;
	u16 weight_light, weight_user;
	u32 total;
	u32 p1, p2;

	if (user->u4AvgR == 0)
		return;

	user_rgain = (user->u4AvgG << 10) / user->u4AvgR;
	user_bgain = (user->u4AvgG << 10) / user->u4AvgB;
	weight_user = user->u4Weight;
	weight_light = handle->sLightCount[handle->uLightFirst].u4Weight + handle->sLightCount[handle->uLightSecond].u4Weight;
	total = weight_user + weight_light;
	p1 = weight_user * 100 / total;
	p2 = weight_light * 100 / total;
	*rgain = (p1 * user_rgain + p2 * *rgain) / 100;
	*bgain = (p1 * user_bgain + p2 * *bgain) / 100;
	pAWB_SetLightGain(handle, AWB_GAIN_USER, *rgain, *bgain);
}

static inline void pAWB_GetUserGain(cam_awb_handle_t *handle, u32 *rgain, u32 *bgain)
{
	const AWB_LIGHT_COUNT *user = &handle->sUserCount[handle->uUserLightFirst];

	pAWB_SetLightGain(handle, AWB_GAIN_USER, 1024, 1024);
	if (user->u4AvgG != 0 && user->u4AvgR != 0 && user->u4AvgB != 0) {
		*rgain = (user->u4AvgG << 10) / user->u4AvgR;
		*bgain = (handle->sUserCount[handle->uLightFirst].u4AvgG << 10) / user->u4AvgB;
		pAWB_SetLightGain(handle, AWB_GAIN_USER, *rgain, *bgain);
	}
}

/* Total colour temperature of the lights found, by their weights */
static u16 pAWB_CalcColorTempByWeight(cam_awb_handle_t *handle)
{
	u32 color_temp = handle->u2ColorTemp;
	u32 nWeightTotal = 0;
	u32 nColorTempTotal = 0;
	u32 nWeight;

	if (handle->uLightFirst < handle->uLightNum) {
		nWeight = handle->sLightCount[handle->uLightFirst].u4Weight / 100;
		nWeightTotal += nWeight;
		nColorTempTotal += nWeight * handle->pCtCurve[handle->uLightFirst].ColorTemp;
	}
	if (handle->uLightSecond < handle->uLightNum) {
		nWeight = handle->sLightCount[handle->uLightSecond].u4Weight / 100;
		nWeightTotal += nWeight;
		nColorTempTotal += nWeight * handle->pCtCurve[handle->uLightSecond].ColorTemp;
	}
	if (handle->uLightThird < handle->uLightNum) {
		nWeight = handle->sLightCount[handle->uLightThird].u4Weight / 100;
		nWeightTotal += nWeight;
		nColorTempTotal += nWeight * handle->pCtCurve[handle->uLightThird].ColorTemp;
	}
	if (nWeightTotal != 0 && nColorTempTotal != 0)
		color_temp = nColorTempTotal / nWeightTotal;
	return color_temp;
}

/* Place of a colour temperature in the plane of the light areas */
static inline int pAWB_ColorTempToXY(cam_awb_handle_t *handle, u16 nCT, u16 *nRGratio, u16 *nBGratio)
{
	const AWB_CT_CURVE *curve;
	s32 nRgain, nBgain;
	s32 ct_offset, ct_total;
	u16 nX = 0, nY = 0;
	int index;
	int nReturn = -1;

	index = pAWB_GetColorTempIndex(handle, nCT);
	if (index == handle->uLightNum) {
		nX = AWB_AREA_MAX;
		nY = 0;
	} else if (index == 0) {
		nX = 0;
		nY = AWB_AREA_MAX;
	} else {
		curve = &handle->pCtCurve[index];
		ct_total = curve[-1].ColorTemp - curve->ColorTemp;
		if (ct_total > 0) {
			ct_offset = nCT - curve->ColorTemp;
			nRgain = curve->Rgain + (curve[-1].Rgain - curve->Rgain) * ct_offset / ct_total;
			nBgain = curve->Bgain + (curve[-1].Bgain - curve->Bgain) * ct_offset / ct_total;
			nX = nRgain > 0 ? 102400 / nRgain : (u16)102400;
			nY = nBgain > 0 ? 102400 / nBgain : (u16)102400;
			nReturn = 0;
		}
	}
	*nRGratio = nX;
	*nBGratio = nY;
	return nReturn;
}

static inline bool pAWB_LogGains(cam_awb_handle_t *handle)
{
	return handle->uDbgLevel >= 1 && handle->uDbgLevel <= 3;
}

static inline bool pAWB_GetPrevGain2(cam_awb_handle_t *handle, u32 *rgain, u32 *bgain)
{
	s32 i;

	for (i = 0; i < 8; i++) {
		if (pAWB_LogGains(handle))
			ISP_VERBOSE("PreGain[%d]: %d, %d, %d, %d\n", (int)i, (int)handle->asPreGain[i].u4FrameCnt,
				    (int)handle->asPreGain[i].u4Confidence, (int)handle->asPreGain[i].Rgain,
				    (int)handle->asPreGain[i].Bgain);
	}
	*rgain = handle->asPreGain[0].Rgain;
	*bgain = handle->asPreGain[0].Bgain;
	pAWB_SetLightGain(handle, AWB_GAIN_PRE, *rgain, *bgain);
	return TRUE;
}

static inline bool pAWB_GainLimitByUser(cam_awb_handle_t *handle, u32 *rgain, u32 *bgain)
{
	if (!handle->sCtLimitAttr.bEnable || handle->sCtLimitAttr.eOpType != AWB_CT_LIMIT_MANUAL)
		return FALSE;

	if (*rgain > *bgain) {
		*rgain = MIN(*rgain, handle->sCtLimitAttr.u2HighRgLimit);
		*bgain = MAX(*bgain, handle->sCtLimitAttr.u2HighBgLimit);
	} else {
		*rgain = MAX(*rgain, handle->sCtLimitAttr.u2LowRgLimit);
		*bgain = MIN(*bgain, handle->sCtLimitAttr.u2LowBgLimit);
	}
	if (pAWB_LogGains(handle))
		ISP_VERBOSE("[AWB_Limit_%d]: HRg=%d,HBg%d,LRg=%d,LBg=%d\n", (int)handle->u4SyncFrameCnt,
			    handle->sCtLimitAttr.u2HighRgLimit, handle->sCtLimitAttr.u2HighBgLimit,
			    handle->sCtLimitAttr.u2LowRgLimit, handle->sCtLimitAttr.u2LowBgLimit);
	return TRUE;
}

static inline void pAWB_ShowDebugLog(cam_awb_handle_t *handle)
{
	s8 i;

	if (handle->bDebugInfoShow != TRUE)
		return;

	if (handle->u4ProcessFrameCount % handle->u4IntervalFrameCount == 0) {
		ISP_VERBOSE("****************************** [%s] - S ******************************\n", __FUNCTION__);
		ISP_VERBOSE("[AWB_%04d] CurrRg = %05d, CurrBg = %05d, ApplyRg = %05d, ApplyBg = %05d, TRg = %05d, TBg = %05d, 1st = %02d, 2nd = %02d, 3rd = %02d, LV = %03d, Stable = %01d, CT = %05d, WPen = %02d, WP = %02d",
			    (int)handle->u4SyncFrameCnt, (int)handle->sCurGain.Rgain, (int)handle->sCurGain.Bgain,
			    (int)handle->sApplyGain.Rgain, (int)handle->sApplyGain.Bgain,
			    handle->asLightGain[AWB_GAIN_TARGET].Rgain, handle->asLightGain[AWB_GAIN_TARGET].Bgain,
			    handle->uLightFirst, handle->uLightSecond, handle->uLightThird, (int)handle->u4LvValue,
			    handle->IsStable, handle->u2ColorTemp, handle->bWpWeightEnable, handle->uRefWPInd);
		for (i = 0; i < handle->uLightNum; i++)
			ISP_VERBOSE("LT[%02d] : Counts / Weight = %05d / %05d", i, (int)handle->sLightCount[i].u4Count,
				    (int)handle->sLightCount[i].u4Weight);
		for (i = 0; i < handle->uLightNum; i++)
			ISP_VERBOSE("WpWt[%02d] : WpWeight / ChkWpWeight = %03d / %03d", i, AwbWpWeight[i],
				    (int)handle->u4ChkWpWeight[i]);
		for (i = 0; i < handle->uLightNum; i++)
			ISP_VERBOSE("DynWt[%02d] : Current / Target = %03d / %03d", i, AwbDynamicCTWeight[0][i],
				    AwbDynamicCTWeight[1][i]);
		for (i = 0; i < AWB_SPECIAL_NUM; i++)
			ISP_VERBOSE("SP[%02d] : %05d,", i, (int)handle->sSpecialCount[i].u4Count);
		ISP_VERBOSE("NoFound : %05d, Total : %05d, Speed : %03d,", (int)handle->u4NoFoundCount,
			    (int)handle->u4TotalCount, handle->u2Speed);
		ISP_VERBOSE("Conv : %03d, ConvOut : %03d,", handle->u2CnvgThd, handle->u2CnvgOutThd);
		ISP_VERBOSE("Rg1 = %05d, Bg1 = %05d, Rg2 = %05d, Bg2 = %05d, Rg3 = %05d, Bg3 = %05d, Rg4 = %05d, Bg4 = %05d\n",
			    handle->asLightGain[AWB_GAIN_NORMAL].Rgain, handle->asLightGain[AWB_GAIN_NORMAL].Bgain,
			    handle->asLightGain[AWB_GAIN_COMP].Rgain, handle->asLightGain[AWB_GAIN_COMP].Bgain,
			    handle->asLightGain[AWB_GAIN_USER].Rgain, handle->asLightGain[AWB_GAIN_USER].Bgain,
			    handle->asLightGain[AWB_GAIN_MIX_2].Rgain, handle->asLightGain[AWB_GAIN_MIX_2].Bgain);
		ISP_VERBOSE("****************************** [%s] - E ******************************\n", __FUNCTION__);
	}
	handle->bDebugInfoShow = FALSE;
}

static inline bool pAWB_CalcGain(cam_awb_handle_t *handle)
{
	u32 rgain, bgain;
	u32 default_rgain, default_bgain;
	u16 diff_frame;
	s32 i;
	u32 nColorTemp;
	static u32 nStableCnt;

	handle->pAWB_GetDebugLevel(handle);
	pAWB_GetDaylightGain(handle, &default_rgain, &default_bgain);
	diff_frame = handle->u4SyncFrameCnt - handle->u4InitFrameCnt;
	nColorTemp = handle->u2ColorTemp;

	if (handle->uLightFirst < handle->uLightNum) {
		pAWB_GetLightGain(handle, &rgain, &bgain);
		nColorTemp = pAWB_CalcColorTempByWeight(handle);
		pAWB_SpecialCompensate(handle, &rgain, &bgain, &nColorTemp);
		pAWB_MixDaylightGain(handle, default_rgain, default_bgain, &rgain, &bgain);
		pAWB_GetPreferenceGain(handle, &rgain, &bgain);
		if (pAWB_UserAreaInUse(handle) && handle->uUserLightFirst < AWB_USER_NUM)
			pAWB_MixUserGain(handle, &rgain, &bgain);
		else
			pAWB_SetLightGain(handle, AWB_GAIN_USER, 1024, 1024);

		for (i = 7; i > 0; i--)
			handle->asPreGain[i] = handle->asPreGain[i - 1];
		handle->asPreGain[0].Rgain = rgain;
		handle->asPreGain[0].Bgain = bgain;
		handle->asPreGain[0].u4Confidence = (handle->sLightCount[handle->uLightFirst].u4Count +
						     handle->sLightCount[handle->uLightSecond].u4Count) * 100 /
						    (handle->u4TotalCount + 1);
		handle->asPreGain[0].u4FrameCnt = handle->u4SyncFrameCnt;
	} else {
		pAWB_GetPrevGain2(handle, &rgain, &bgain);
		pAWB_GainLimitByUser(handle, &rgain, &bgain);
		if (pAWB_UserAreaInUse(handle) && handle->uUserLightFirst < AWB_USER_NUM)
			pAWB_GetUserGain(handle, &rgain, &bgain);
		if (pAWB_LogGains(handle))
			ISP_VERBOSE("[AWB_Out_%d]: Rg=%d,Bg=%d\n", (int)handle->u4SyncFrameCnt, (int)rgain, (int)bgain);
	}
	pAWB_SetLightGain(handle, AWB_GAIN_TARGET, rgain, bgain);

	if (handle->pAWB_isConverged(handle) == FALSE) {
		if (diff_frame > handle->uDoFastAWBThr) {
			handle->sCurGain.Rgain = pAWB_GetSlowChange(handle, handle->sCurGain.Rgain, rgain);
			handle->sCurGain.Bgain = pAWB_GetSlowChange(handle, handle->sCurGain.Bgain, bgain);
		} else {
			handle->sCurGain.Rgain = rgain;
			handle->sCurGain.Bgain = bgain;
		}
		handle->sCTGain.Rgain = handle->asLightGain[AWB_GAIN_COMP].Rgain;
		handle->sCTGain.Ggain = 1024;
		handle->sCTGain.Bgain = handle->asLightGain[AWB_GAIN_COMP].Bgain;
		handle->u2ColorTemp = pAWB_GetSmoothBySpeed(handle, handle->u2Speed, handle->u2ColorTemp, nColorTemp);
		if (handle->uDbgLevel == 3)
			handle->bDebugInfoShow = TRUE;
		nStableCnt = 0;
		handle->bForceUpdate = FALSE;
	} else {
		if (handle->bForceUpdate) {
			handle->bForceUpdate = FALSE;
			nStableCnt = 0;
			handle->u2ColorTemp = pAWB_CalcColorTempByWeight(handle);
		}
		if (nStableCnt < 3) {
			nStableCnt++;
			handle->sCurGain.Rgain = pAWB_GetSmoothBySpeed(handle, 50, handle->sCurGain.Rgain, rgain);
			handle->sCurGain.Bgain = pAWB_GetSmoothBySpeed(handle, 50, handle->sCurGain.Bgain, bgain);
			handle->u2ColorTemp = pAWB_GetSmoothBySpeed(handle, 50, handle->u2ColorTemp, nColorTemp);
			if (handle->uDbgLevel == 3)
				handle->bDebugInfoShow = TRUE;
		}
	}

	if (handle->uDbgLevel == 1) {
		if (handle->u4ProcessFrameCount % handle->u4IntervalFrameCount == 0)
			ISP_VERBOSE("[AWB] Rgain = %05d, Bgain = %05d, CT = %05d, LT = %02d, %02d, %02d, Stable = %01d, LV = %03d\n",
				    (int)handle->sCurGain.Rgain, (int)handle->sCurGain.Bgain, handle->u2ColorTemp,
				    handle->uLightFirst, handle->uLightSecond, handle->uLightThird, handle->IsStable,
				    (int)handle->u4LvValue);
	}
	if (handle->uDbgLevel == 2) {
		if (handle->uLightFirst < handle->uLightNum)
			handle->bDebugInfoShow = TRUE;
		else if (handle->u4ProcessFrameCount % handle->u4IntervalFrameCount == 0)
			ISP_VERBOSE("[AWB_%05d] Rgain = %05d, Bgain = %05d, CT = %05d, LT = %02d, %02d, %02d, Stable = %01d, LV = %03d\n",
				    (int)handle->u4SyncFrameCnt, (int)handle->sCurGain.Rgain, (int)handle->sCurGain.Bgain,
				    handle->u2ColorTemp, handle->uLightFirst, handle->uLightSecond, handle->uLightThird,
				    handle->IsStable, (int)handle->u4LvValue);
	}
	return TRUE;
}

static bool pAWB_isConverged(cam_awb_handle_t *handle)
{
	const AWB_RBGAIN *target = &handle->asLightGain[AWB_GAIN_TARGET];
	bool result = FALSE;
	u32 u4RgainUpper, u4RgainLower;
	u32 u4BgainUpper, u4BgainLower;

	if (handle->IsStable == 1) {
		u4RgainUpper = MIN(handle->sCurGain.Rgain + handle->u2CnvgOutThd, AWB_GAIN_MAX);
		u4RgainLower = MAX(handle->sCurGain.Rgain - handle->u2CnvgOutThd, 0);
		u4BgainUpper = MIN(handle->sCurGain.Bgain + handle->u2CnvgOutThd, AWB_GAIN_MAX);
		u4BgainLower = MAX(handle->sCurGain.Bgain - handle->u2CnvgOutThd, 0);
	} else {
		u4RgainUpper = MIN(handle->sCurGain.Rgain + handle->u2CnvgThd, AWB_GAIN_MAX);
		u4RgainLower = MAX(handle->sCurGain.Rgain - handle->u2CnvgThd, 0);
		u4BgainUpper = MIN(handle->sCurGain.Bgain + handle->u2CnvgThd, AWB_GAIN_MAX);
		u4BgainLower = MAX(handle->sCurGain.Bgain - handle->u2CnvgThd, 0);
	}

	if (target->Rgain <= u4RgainUpper && target->Rgain >= u4RgainLower &&
	    target->Bgain <= u4BgainUpper && target->Bgain >= u4BgainLower)
		result = TRUE;
	handle->IsStable = result;
	return result;
}

static inline int pAWB_GainStrength(cam_awb_handle_t *handle)
{
	if (handle->uRGStrength != 128)
		handle->sApplyGain.Rgain = handle->sCurGain.Rgain * handle->uRGStrength >> 7;
	else
		handle->sApplyGain.Rgain = handle->sCurGain.Rgain;

	if (handle->uBGStrength != 128)
		handle->sApplyGain.Bgain = handle->sCurGain.Bgain * handle->uBGStrength >> 7;
	else
		handle->sApplyGain.Bgain = handle->sCurGain.Bgain;
	return 0;
}

static int pAWB_Process(cam_awb_handle_t *handle)
{
	handle->pAWB_SetDebugParam(handle);
	if (handle->bWpWeightEnable == TRUE) {
		pAWB_CheckRefWhitePoint(handle);
		pAWB_GetLightSourceExt(handle);
	} else {
		pAWB_GetLightSource(handle);
	}
	pAWB_GetUserLight(handle);
	pAWB_CalcGain(handle);
	pAWB_GainStrength(handle);
	pAWB_ShowDebugLog(handle);
	pAWB_ApplyGain(handle);
	return 0;
}

static inline void pAWB_ManualGain(cam_awb_handle_t *handle)
{
	bool update = TRUE;
	MWB_GAIN sWBGain;
	const AWB_RBGAIN *preset = handle->pPresetGain;

	if (handle->uDbgApi == 2)
		ISP_LOG("[%s] CtrlMode=%d\n", __FUNCTION__, handle->eAwbCtrlMode);

	if (handle->eAwbCtrlMode == AWB_CONTROL_MANUAL) {
		sWBGain.u2Rgain = handle->sMwbAttr.u2Rgain;
		sWBGain.u2Grgain = handle->sMwbAttr.u2Grgain;
		sWBGain.u2Gbgain = handle->sMwbAttr.u2Gbgain;
		sWBGain.u2Bgain = handle->sMwbAttr.u2Bgain;
		handle->pAWB_SetAllGain(handle, sWBGain);
		return;
	}

	switch (handle->eAwbCtrlMode) {
	case AWB_CONTROL_SUNLIGHT:
		ISP_DBG("[%s] WHITEBALANCEMODE_DAYLIGHT\n", __FUNCTION__);
		preset += 1;
		break;
	case AWB_CONTROL_CLOUDY:
		ISP_DBG("[%s] WHITEBALANCEMODE_CLOUDY\n", __FUNCTION__);
		preset += 8;
		break;
	case AWB_CONTROL_SHADE:
		ISP_DBG("[%s] WHITEBALANCEMODE_SHADE\n", __FUNCTION__);
		break;
	case AWB_CONTROL_TUNGSTEN:
		ISP_DBG("[%s] WHITEBALANCEMODE_TUNGSTEN\n", __FUNCTION__);
		preset += 4;
		break;
	case AWB_CONTROL_FLUORESCENT:
		ISP_DBG("[%s] WHITEBALANCEMODE_FLUORESCENT\n", __FUNCTION__);
		preset += 3;
		break;
	case AWB_CONTROL_INCANDESCENT:
		ISP_DBG("[%s] WHITEBALANCEMODE_TUNGSTEN\n", __FUNCTION__);
		preset += 5;
		break;
	case AWB_CONTROL_HORIZON:
		ISP_DBG("[%s] WHITEBALANCEMODE_TUNGSTEN\n", __FUNCTION__);
		preset += 6;
		break;
	default:
		ISP_DBG("[%s] Undefined AWB mode = %d\n", __FUNCTION__, handle->eAwbSceneMode);
		update = FALSE;
		break;
	}
	if (update) {
		handle->sApplyGain.Rgain = preset->Rgain;
		handle->sApplyGain.Bgain = preset->Bgain;
		pAWB_ApplyGain(handle);
		ISP_LOG("[%s] Apply Rgain=%d,Grgain=%d,Gbgain=%d,Bgain=%d\n", __FUNCTION__, (int)handle->sCurIspGain.Rgain,
			(int)handle->sCurIspGain.Grgain, (int)handle->sCurIspGain.Gbgain, (int)handle->sCurIspGain.Bgain);
	}
}

static inline void pAWB_NightGain(cam_awb_handle_t *handle)
{
	MWB_GAIN sWBGain;

	sWBGain.u2Rgain = 1024;
	sWBGain.u2Grgain = 1024;
	sWBGain.u2Gbgain = 1024;
	sWBGain.u2Bgain = 1024;
	handle->pAWB_SetAllGain(handle, sWBGain);
}

static int pAWB_GetOpMode(cam_awb_handle_t *handle, u16 *OpMode)
{
	*OpMode = handle->eAwbOpMode;
	return 0;
}

static int pAWB_SetOpMode(cam_awb_handle_t *handle, AWB_OP_MODE mode)
{
	if (handle->eAwbState == AWB_SM_CAL) {
		pthread_mutex_lock(&handle->CmdMutex);
		handle->eAwbOpMode = mode;
		pthread_mutex_unlock(&handle->CmdMutex);
	} else {
		handle->eAwbOpMode = mode;
	}
	return 0;
}

static int pAWB_SetApiState(cam_awb_handle_t *handle, AWB_API_STATE state)
{
	ISP_DBG("[%s] state = %d \n", __FUNCTION__, state);
	pthread_mutex_lock(&handle->CmdMutex);
	handle->eAwbApiState = state;
	if (state == AWB_API_STATE_PAUSE)
		handle->eAwbState = AWB_SM_PAUSE;
	else
		handle->eAwbState = AWB_SM_RESUME;
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAWB_GetApiState(cam_awb_handle_t *handle, AWB_API_STATE *state)
{
	*state = handle->eAwbApiState;
	return 0;
}

static int pAWB_SetApiMode(cam_awb_handle_t *handle, AWB_API_MODE mode)
{
	ISP_DBG("[%s] mode = %d \n", __FUNCTION__, mode);
	pthread_mutex_lock(&handle->CmdMutex);
	handle->eAwbApiMode = mode;
	if (handle->eAwbApiState != AWB_API_STATE_PAUSE) {
		if (mode == AWB_API_MODE_MANUAL) {
			handle->eAwbMode = AWB_MODE_MANUAL;
			handle->eAwbCtrlMode = AWB_CONTROL_MANUAL;
			handle->eAwbState = AWB_SM_MANUAL;
		} else {
			handle->eAwbMode = AWB_MODE_AUTO;
			handle->eAwbCtrlMode = AWB_CONTROL_AUTO;
			handle->eAwbState = AWB_SM_RESUME;
		}
	}
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAWB_GetApiMode(cam_awb_handle_t *handle, AWB_API_MODE *mode)
{
	*mode = handle->eAwbApiMode;
	return 0;
}

static int pAWB_SetMode(cam_awb_handle_t *handle, AWB_MODE mode)
{
	pthread_mutex_lock(&handle->CmdMutex);
	handle->eAwbMode = mode;
	if (mode == AWB_MODE_MANUAL) {
		handle->eAwbState = AWB_SM_MANUAL;
		handle->eAwbCtrlMode = AWB_CONTROL_MANUAL;
	} else {
		handle->eAwbState = AWB_SM_RESUME;
		handle->eAwbCtrlMode = AWB_CONTROL_AUTO;
	}
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAWB_SetScene(cam_awb_handle_t *handle, AWB_SCENE scene)
{
	ISP_DBG("[%s] scene = %d \n", __FUNCTION__, scene);
	pthread_mutex_lock(&handle->CmdMutex);
	handle->eAwbSceneMode = scene;
	handle->eAwbState = AWB_SM_MANUAL;
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAWB_SetFastMode(cam_awb_handle_t *handle, bool enable)
{
	handle->bFastMode = enable;
	handle->u2Speed = 100;
	return 0;
}

static int pAWB_SetAWBWin(cam_awb_handle_t *handle, ISP_AEAWB_WIN awb_win)
{
	return 0;
}

static u8 pAWB_WaitAWBStable(cam_awb_handle_t *handle)
{
	int i;

	ISP_DBG("[%s]\n", __FUNCTION__);
	usleep(100000);
	for (i = 0; i < 9; i++) {
		if (handle->IsStable) {
			ISP_DBG("AWB stable\n");
			return 0;
		}
		usleep(100000);
	}
	ISP_DBG("AWB maybe not stable!\n");
	return 1;
}

static int pAWB_SetGain(cam_awb_handle_t *handle, AWB_GAIN awb_gain)
{
	if (handle->eAwbMode != AWB_MODE_MANUAL)
		return -1;

	handle->sApplyGain.Rgain = awb_gain.Rgain;
	handle->sApplyGain.Bgain = awb_gain.Bgain;
	pAWB_ApplyGain(handle);
	return 0;
}

static int pAWB_SetCheckingIROff(cam_awb_handle_t *handle, bool enable)
{
	pthread_mutex_lock(&handle->CmdMutex);
	handle->bCheckIROff = enable;
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAWB_GetGain(cam_awb_handle_t *handle, AWB_GAIN *awb_gain)
{
	awb_gain->Rgain = handle->sApplyGain.Rgain;
	awb_gain->Ggain = handle->sApplyGain.Ggain;
	awb_gain->Bgain = handle->sApplyGain.Bgain;
	return 0;
}

bool pAWB_GetLockStatus(cam_awb_handle_t *handle)
{
	return handle->eAwbState == AWB_SM_RESUME;
}

bool pAWB_GetLockSupport(cam_awb_handle_t *handle)
{
	return TRUE;
}

static u8 pAWB_IsStable(cam_awb_handle_t *handle)
{
	return handle->IsStable;
}

static int pAWB_Enable(cam_awb_handle_t *handle)
{
	pthread_mutex_lock(&handle->CmdMutex);
	handle->eAwbState = AWB_SM_START;
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAWB_Disable(cam_awb_handle_t *handle)
{
	pthread_mutex_lock(&handle->CmdMutex);
	handle->eAwbState = AWB_SM_STOP;
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAWB_GetSMState(cam_awb_handle_t *handle)
{
	return handle->eAwbState;
}

static int pAWB_Pause(cam_awb_handle_t *handle)
{
	pthread_mutex_lock(&handle->CmdMutex);
	handle->eAwbState = AWB_SM_PAUSE;
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAWB_Resume(cam_awb_handle_t *handle)
{
	pthread_mutex_lock(&handle->CmdMutex);
	if (handle->eAwbMode == AWB_MODE_AUTO)
		handle->eAwbState = AWB_SM_RESUME;
	else
		handle->eAwbState = AWB_SM_PAUSE;
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAWB_GetConvergeSpeed(cam_awb_handle_t *handle, u16 *speed)
{
	*speed = handle->u2Speed;
	return 0;
}

static int pAWB_SetConvergeSpeed(cam_awb_handle_t *handle, u16 speed)
{
	if (speed < 1 || speed > 100)
		return -1;
	handle->u2Speed = speed;
	return 0;
}

static int pAWB_GetConvergeThd(cam_awb_handle_t *handle, u8 *threshold)
{
	*threshold = handle->u2CnvgThd;
	return 0;
}

static int pAWB_SetConvergeThd(cam_awb_handle_t *handle, u8 threshold)
{
	handle->u2CnvgThd = threshold;
	handle->u2CnvgOutThd = handle->u2CnvgThd + 32;
	return 0;
}

static int pAWB_GetGainStrength(cam_awb_handle_t *handle, u8 *RGstreh, u8 *BGstreh)
{
	*RGstreh = handle->uRGStrength;
	*BGstreh = handle->uBGStrength;
	return 0;
}

static int pAWB_SetGainStrength(cam_awb_handle_t *handle, u8 RGstreh, u8 BGstreh)
{
	handle->uRGStrength = RGstreh;
	handle->uBGStrength = BGstreh;
	return 0;
}

static inline int pAWB_SetLightRange(cam_awb_handle_t *handle, u16 nHighCT, u16 nLowCT)
{
	int start_idx, end_idx;

	start_idx = pAWB_GetColorTempIndex(handle, nHighCT);
	end_idx = pAWB_GetColorTempIndex(handle, nLowCT);
	if (start_idx >= handle->uLightNum)
		start_idx = 0;
	if (end_idx >= handle->uLightNum)
		end_idx = handle->uLightNum - 1;

	pthread_mutex_lock(&handle->CmdMutex);
	handle->uLightStart = start_idx;
	handle->uLightEnd = end_idx;
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAWB_SetCtHighLow(cam_awb_handle_t *handle, u16 uHighCT, u16 uLowCT)
{
	u16 x_max, x_min;
	u16 y_max, y_min;

	handle->u2HighCT = uHighCT * 100;
	handle->u2LowCT = uLowCT * 100;
	pAWB_ColorTempToXY(handle, handle->u2HighCT, &x_min, &y_max);
	pAWB_ColorTempToXY(handle, handle->u2LowCT, &x_max, &y_min);

	pthread_mutex_lock(&handle->CmdMutex);
	handle->u2AreaXMax = x_max;
	handle->u2AreaXMin = x_min;
	handle->u2AreaYMax = y_max;
	handle->u2AreaYMin = y_min;
	pthread_mutex_unlock(&handle->CmdMutex);

	pAWB_SetLightRange(handle, handle->u2HighCT, handle->u2LowCT);
	return 0;
}

static int pAWB_GetCtHighLow(cam_awb_handle_t *handle, u16 *uHighCT, u16 *uLowCT)
{
	*uHighCT = handle->u2HighCT / 100;
	*uLowCT = handle->u2LowCT / 100;
	return 0;
}

static int pAWB_GetAwbAttr(cam_awb_handle_t *handle, AWB_ATTR_S *pAwbAttr)
{
	handle->sAwbAttr.u2Speed = handle->u2Speed;
	memcpy(pAwbAttr, &handle->sAwbAttr, sizeof(AWB_ATTR_S));
	return 0;
}

static int pAWB_SetAwbAttr(cam_awb_handle_t *handle, AWB_ATTR_S *sAwbAttr)
{
	memcpy(&handle->sAwbAttr, sAwbAttr, sizeof(AWB_ATTR_S));
	return handle->pAWB_SetConvergeSpeed(handle, sAwbAttr->u2Speed);
}

static int pAWB_GetAwbAlgType(cam_awb_handle_t *handle, u16 *eAwbAlgType)
{
	*eAwbAlgType = handle->eAwbAlgMode;
	return 0;
}

static int pAWB_SetAwbAlgType(cam_awb_handle_t *handle, u16 eAwbAlgType)
{
	if (eAwbAlgType >= AWB_ALG_NUM)
		return -1;

	pthread_mutex_lock(&handle->CmdMutex);
	handle->eAwbAlgMode = eAwbAlgType;
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAWB_GetMwbAttr(cam_awb_handle_t *handle, MWB_ATTR_S *pMwbAttr)
{
	*pMwbAttr = handle->sMwbAttr;
	return 0;
}

static int pAWB_SetMwbAttr(cam_awb_handle_t *handle, MWB_ATTR_S *sMwbAttr)
{
	handle->sMwbAttr = *sMwbAttr;
	return 0;
}

static int pAWB_GetUserExtraArea(cam_awb_handle_t *handle, AWB_EXTRA_LT_S *pExtraAttr)
{
	int i;

	pExtraAttr->bEnable = handle->bEnableUserArea;
	for (i = 0; i < AWB_USER_NUM; i++) {
		pExtraAttr->pUserArea[i].u2WhiteRgain = handle->sUserArea[i].u2WhiteRgain;
		pExtraAttr->pUserArea[i].u2WhiteBgain = handle->sUserArea[i].u2WhiteBgain;
		pExtraAttr->pUserArea[i].u2LvValue = handle->sUserArea[i].u2LvValue;
		pExtraAttr->pUserArea[i].uAreaSize = handle->sUserArea[i].uAreaSize;
		pExtraAttr->pUserArea[i].bExclude = handle->sUserArea[i].bExclude;
	}
	return 0;
}

/* A square around each white point; one that is not usable gets an area no pixel falls into */
static int pAWB_SetUserExtraArea(cam_awb_handle_t *handle, AWB_EXTRA_LT_S pExtraAttr)
{
	const AWB_WHITE_LT_S *user;
	AWB_LIGHT_AREA *area;
	int i;
	s32 nX, nY;
	s32 StartX, EndX, StartY, EndY;
	s32 nStart, nOffset;

	handle->bEnableUserArea = pExtraAttr.bEnable;
	for (i = 0; i < AWB_USER_NUM; i++) {
		handle->sUserArea[i].u2WhiteRgain = pExtraAttr.pUserArea[i].u2WhiteRgain;
		handle->sUserArea[i].u2WhiteBgain = pExtraAttr.pUserArea[i].u2WhiteBgain;
		handle->sUserArea[i].u2LvValue = pExtraAttr.pUserArea[i].u2LvValue;
		handle->sUserArea[i].uAreaSize = pExtraAttr.pUserArea[i].uAreaSize;
		handle->sUserArea[i].bExclude = pExtraAttr.pUserArea[i].bExclude;
	}

	memset(AwbLightUserArea, 1, sizeof(AwbLightUserArea));
	memset(AwbLightUserParam, 0, sizeof(AwbLightUserParam));

	for (i = 0; i < AWB_USER_NUM; i++) {
		user = &pExtraAttr.pUserArea[i];
		area = &AwbLightUserArea[i];
		if (user->u2WhiteBgain <= AWB_GAIN_MAX && user->u2WhiteRgain <= AWB_GAIN_MAX && user->uAreaSize != 0 &&
		    user->uAreaSize <= handle->u2AreaSizeMax) {
			pAWB_RBgainToXY(handle, user->u2WhiteRgain, user->u2WhiteBgain, &nX, &nY);
			nStart = user->uAreaSize / 2;
			nOffset = user->uAreaSize % 2;
			StartX = MAX(nX - nStart - nOffset, 0);
			EndX = nX + nStart;
			StartY = MAX(nY - nStart, 0);
			EndY = nY + nStart + nOffset;

			area->P0_X = StartX;
			area->P0_Y = EndY;
			area->P1_X = StartX;
			area->P1_Y = StartY;
			area->P2_X = EndX;
			area->P2_Y = StartY;
			area->P3_X = EndX;
			area->P3_Y = EndY;
			AwbLightUserParam[i].bEnable = TRUE;
		} else {
			area->P0_X = 1;
			area->P0_Y = 1;
			area->P1_X = 1;
			area->P1_Y = 1;
			area->P2_X = 1;
			area->P2_Y = 1;
			area->P3_X = 1;
			area->P3_Y = 1;
			AwbLightUserParam[i].bEnable = FALSE;
		}
		AwbLightUserParam[i].bExclude = user->bExclude;
	}
	return 0;
}

static inline int pAWB_LightAreaShift(cam_awb_handle_t *handle, AWB_LIGHT_AREA *pLightArea, s32 nShiftX, s32 nShiftY)
{
	pLightArea->P0_X = MAX(pLightArea->P0_X + nShiftX, 1);
	pLightArea->P1_X = MAX(pLightArea->P1_X + nShiftX, 1);
	pLightArea->P2_X = MAX(pLightArea->P2_X + nShiftX, 1);
	pLightArea->P3_X = MAX(pLightArea->P3_X + nShiftX, 1);
	pLightArea->P0_Y = MAX(pLightArea->P0_Y + nShiftY, 1);
	pLightArea->P1_Y = MAX(pLightArea->P1_Y + nShiftY, 1);
	pLightArea->P2_Y = MAX(pLightArea->P2_Y + nShiftY, 1);
	pLightArea->P3_Y = MAX(pLightArea->P3_Y + nShiftY, 1);
	return 0;
}

/* The light areas as left, top, width and height of each */
static int pAWB_GetCTCalibParam(cam_awb_handle_t *handle, AWB_CT_CALIB_S *pAwbCalib)
{
	const AWB_LIGHT_AREA *area = handle->pLightArea;
	u16 pStartPx[AWB_CT_NUM], pStartPy[AWB_CT_NUM];
	u16 pWidth[AWB_CT_NUM], pHeight[AWB_CT_NUM];
	int i;

	for (i = 0; i < AWB_CT_NUM; i++) {
		pStartPx[i] = area[i].P0_X;
		pStartPy[i] = area[i].P0_Y;
		pWidth[i] = area[i].P3_X - area[i].P0_X;
		pHeight[i] = area[i].P0_Y - area[i].P1_Y;
	}
	for (i = 0; i < AWB_CT_NUM; i++) {
		pAwbCalib->u2CtParams[i * 4] = pStartPx[i];
		pAwbCalib->u2CtParams[i * 4 + 1] = pStartPy[i];
		pAwbCalib->u2CtParams[i * 4 + 2] = pWidth[i];
		pAwbCalib->u2CtParams[i * 4 + 3] = pHeight[i];
	}
	pAwbCalib->u2StartIdx = handle->uLightStart;
	pAwbCalib->u2EndIdx = handle->uLightEnd;
	return 0;
}

/* Moves a special area with the light area next to it */
static inline void pAWB_SpecialAreaShift(cam_awb_handle_t *handle, AWB_LIGHT_AREA *pSpecialArea, s32 nXoffset, s32 nYoffset)
{
	if (nXoffset != 0 || nYoffset != 0) {
		if (pAWB_LightAreaValid(pSpecialArea))
			pAWB_LightAreaShift(handle, pSpecialArea, nXoffset, nYoffset);
	}
}

static int pAWB_SetCTCalibParam(cam_awb_handle_t *handle, AWB_CT_CALIB_S *pAwbCalib)
{
	u16 pStartPx[AWB_CT_NUM], pStartPy[AWB_CT_NUM];
	u16 pWidth[AWB_CT_NUM], pHeight[AWB_CT_NUM];
	AWB_LIGHT_AREA sLightArea[AWB_CT_NUM];
	int i;
	int nReturn = 0;
	s32 nXoffset, nYoffset;
	bool bDoCalib = FALSE;

	for (i = 0; i < AWB_CT_NUM; i++) {
		pStartPx[i] = pAwbCalib->u2CtParams[i * 4];
		pStartPy[i] = pAwbCalib->u2CtParams[i * 4 + 1];
		pWidth[i] = pAwbCalib->u2CtParams[i * 4 + 2];
		pHeight[i] = pAwbCalib->u2CtParams[i * 4 + 3];
	}

	for (i = 0; i < 5; i++) {
		if (pStartPy[i] <= pStartPy[i + 1])
			nReturn = -1;
	}
	for (i = 5; i < AWB_CT_NUM - 1; i++) {
		if (pStartPx[i] >= pStartPx[i + 1])
			nReturn = -1;
	}
	for (i = 0; i < AWB_CT_NUM; i++) {
		if (pStartPy[i] < pHeight[i])
			nReturn = -1;
		if (pHeight[i] == 0 || pWidth[i] == 0)
			nReturn = -1;
	}
	if (pAwbCalib->u2StartIdx >= AWB_CT_NUM || pAwbCalib->u2EndIdx >= AWB_CT_NUM ||
	    pAwbCalib->u2StartIdx > pAwbCalib->u2EndIdx)
		nReturn = -1;
	if (nReturn != 0)
		return -1;

	for (i = 0; i < AWB_CT_NUM; i++) {
		sLightArea[i].P0_X = pStartPx[i];
		sLightArea[i].P0_Y = pStartPy[i];
		sLightArea[i].P1_X = sLightArea[i].P0_X;
		sLightArea[i].P1_Y = sLightArea[i].P0_Y - pHeight[i];
		sLightArea[i].P2_X = sLightArea[i].P0_X + pWidth[i];
		sLightArea[i].P2_Y = sLightArea[i].P1_Y;
		sLightArea[i].P3_X = sLightArea[i].P2_X;
		sLightArea[i].P3_Y = sLightArea[i].P0_Y;

		if (sLightArea[i].P0_X != AwbLightAreaTotal[i].P0_X || sLightArea[i].P0_Y != AwbLightAreaTotal[i].P0_Y ||
		    sLightArea[i].P1_X != AwbLightAreaTotal[i].P1_X || sLightArea[i].P1_Y != AwbLightAreaTotal[i].P1_Y ||
		    sLightArea[i].P2_X != AwbLightAreaTotal[i].P2_X || sLightArea[i].P2_Y != AwbLightAreaTotal[i].P2_Y ||
		    sLightArea[i].P3_X != AwbLightAreaTotal[i].P3_X || sLightArea[i].P3_Y != AwbLightAreaTotal[i].P3_Y)
			bDoCalib = TRUE;
	}

	pthread_mutex_lock(&handle->CmdMutex);
	if (bDoCalib == TRUE) {
		memcpy(&handle->sCtCalibAttr, pAwbCalib, sizeof(handle->sCtCalibAttr));

		nXoffset = sLightArea[AWB_CT_5000K].P0_X - AwbLightAreaTotal[AWB_CT_5000K].P0_X;
		nYoffset = sLightArea[AWB_CT_5000K].P0_Y - AwbLightAreaTotal[AWB_CT_5000K].P0_Y;
		pAWB_SpecialAreaShift(handle, &AwbSpecialArea[AWB_SPECIAL_GREEN1], nXoffset, nYoffset);
		pAWB_SpecialAreaShift(handle, &AwbSpecialArea[AWB_SPECIAL_GREEN2], nXoffset, nYoffset);

		nXoffset = sLightArea[AWB_CT_5000K].P3_X - AwbLightAreaTotal[AWB_CT_5000K].P3_X;
		nYoffset = sLightArea[AWB_CT_5000K].P3_Y - AwbLightAreaTotal[AWB_CT_5000K].P3_Y;
		pAWB_SpecialAreaShift(handle, &AwbSpecialArea[AWB_SPECIAL_DARKSKIN], nXoffset, nYoffset);

		nXoffset = sLightArea[AWB_CT_2300K].P0_X - AwbLightAreaTotal[AWB_CT_2300K].P0_X;
		nYoffset = sLightArea[AWB_CT_2300K].P0_Y - AwbLightAreaTotal[AWB_CT_2300K].P0_Y;
		pAWB_SpecialAreaShift(handle, &AwbSpecialArea[AWB_SPECIAL_RED], nXoffset, nYoffset);

		nXoffset = sLightArea[AWB_CT_HIGH_2].P0_X - AwbLightAreaTotal[AWB_CT_HIGH_2].P0_X;
		nYoffset = sLightArea[AWB_CT_HIGH_2].P0_Y - AwbLightAreaTotal[AWB_CT_HIGH_2].P0_Y;
		pAWB_SpecialAreaShift(handle, &AwbSpecialArea[AWB_SPECIAL_BLUE], nXoffset, nYoffset);

		memcpy(AwbLightAreaTotal, sLightArea, sizeof(sLightArea));
		memcpy(AwbCaliLightArea, AwbLightAreaTotal, handle->uLightNum * sizeof(AWB_LIGHT_AREA));
		memcpy(AwbCaliSpecialArea, AwbSpecialArea, sizeof(AwbCaliSpecialArea));

		handle->pLightArea = AwbLightAreaTotal;
		handle->pSpecialArea = AwbSpecialArea;
		handle->pCtCurve = AwbCtCurve;
		pAWB_CurveFromArea(handle, AwbLightAreaTotal);

		handle->sCalibGlobalAttr.u2RefColorTemp = handle->pCtCurve[AWB_CT_6500K].ColorTemp;
		handle->sCalibGlobalAttr.Rgain = handle->pCtCurve[AWB_CT_6500K].Rgain;
		handle->sCalibGlobalAttr.Bgain = handle->pCtCurve[AWB_CT_6500K].Bgain;
		handle->uAreaScale = 0;
	}
	handle->uLightStart = pAwbCalib->u2StartIdx;
	handle->uLightEnd = pAwbCalib->u2EndIdx;
	handle->u2HighCT = handle->pCtCurve[handle->uLightStart].ColorTemp;
	handle->u2LowCT = handle->pCtCurve[handle->uLightEnd].ColorTemp;
	handle->bForceUpdate = TRUE;
	pthread_mutex_unlock(&handle->CmdMutex);
	return nReturn;
}

static int pAWB_GetUnitCalibGain(cam_awb_handle_t *handle, u16 *Rgain, u16 *Bgain)
{
	u64 SumR = 0, SumG = 0, SumB = 0;
	u32 i;

	pthread_mutex_lock(&handle->CmdMutex);
	for (i = 0; i < AWB_STATIS_W * AWB_STATIS_H; i++) {
		if (pAWB_PixelValid(handle, &AwbIspStatis[i])) {
			SumR += AwbIspStatis[i].uAvgR;
			SumG += AwbIspStatis[i].uAvgG;
			SumB += AwbIspStatis[i].uAvgB;
		}
	}
	if (SumR == 0)
		SumR = 1;
	if (SumB == 0)
		SumB = 1;
	if (SumG == 0)
		SumG = 1;
	*Rgain = (SumG << 10) / SumR;
	*Bgain = (SumG << 10) / SumB;
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAWB_VerifyUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_ATTR_S *sCalibData)
{
	if (sCalibData->u4CaliNum == 2) {
		if (sCalibData->sGolden.u2HighRg < sCalibData->sGolden.u2LowRg ||
		    sCalibData->sGolden.u2HighBg > sCalibData->sGolden.u2LowBg ||
		    sCalibData->sModule.u2HighRg < sCalibData->sModule.u2LowRg ||
		    sCalibData->sModule.u2HighBg > sCalibData->sModule.u2LowBg)
			return -1;
	}
	return 0;
}

static int pAWB_DoUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_STATE nCalibState, AWB_UNIT_CALIB_ATTR_S *sCalibData)
{
	int nReturn;
	u16 nCalibRgain, nCalibBgain;

	switch (nCalibState) {
	case AWB_UNIT_CALIB_GOLDEN_H:
		nReturn = pAWB_GetUnitCalibGain(handle, &nCalibRgain, &nCalibBgain);
		handle->asCaliGain[0].Rgain = nCalibRgain;
		handle->asCaliGain[0].Bgain = nCalibBgain;
		sCalibData->sGolden.u2HighRg = nCalibRgain;
		sCalibData->sGolden.u2HighBg = nCalibBgain;
		break;
	case AWB_UNIT_CALIB_GOLDEN_L:
		nReturn = pAWB_GetUnitCalibGain(handle, &nCalibRgain, &nCalibBgain);
		handle->asCaliGain[2].Rgain = nCalibRgain;
		handle->asCaliGain[2].Bgain = nCalibBgain;
		sCalibData->sGolden.u2LowRg = nCalibRgain;
		sCalibData->sGolden.u2LowBg = nCalibBgain;
		break;
	case AWB_UNIT_CALIB_H:
		nReturn = pAWB_GetUnitCalibGain(handle, &nCalibRgain, &nCalibBgain);
		handle->asCaliGain[1].Rgain = nCalibRgain;
		handle->asCaliGain[1].Bgain = nCalibBgain;
		sCalibData->sModule.u2HighRg = nCalibRgain;
		sCalibData->sModule.u2HighBg = nCalibBgain;
		break;
	case AWB_UNIT_CALIB_L:
		nReturn = pAWB_GetUnitCalibGain(handle, &nCalibRgain, &nCalibBgain);
		handle->asCaliGain[3].Rgain = nCalibRgain;
		handle->asCaliGain[3].Bgain = nCalibBgain;
		sCalibData->sModule.u2LowRg = nCalibRgain;
		sCalibData->sModule.u2LowBg = nCalibBgain;
		break;
	case AWB_UNIT_CALIB_VERIFY:
		nReturn = handle->pAWB_VerifyUnitCalibration(handle, sCalibData);
		break;
	default:
		nReturn = -1;
		break;
	}
	return nReturn;
}

static int pAWB_ApplyUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_ATTR_S *sCalibData)
{
	int nReturn;

	nReturn = pAWB_VerifyUnitCalibration(handle, sCalibData);
	if (nReturn != -1) {
		handle->u2CaliLightNum = sCalibData->u4CaliNum;
		handle->asCaliGain[0].Rgain = sCalibData->sGolden.u2HighRg;
		handle->asCaliGain[0].Bgain = sCalibData->sGolden.u2HighBg;
		handle->asCaliGain[1].Rgain = sCalibData->sModule.u2HighRg;
		handle->asCaliGain[1].Bgain = sCalibData->sModule.u2HighBg;
		handle->asCaliGain[2].Rgain = sCalibData->sGolden.u2LowRg;
		handle->asCaliGain[2].Bgain = sCalibData->sGolden.u2LowBg;
		handle->asCaliGain[3].Rgain = sCalibData->sModule.u2LowRg;
		handle->asCaliGain[3].Bgain = sCalibData->sModule.u2LowBg;
		nReturn = handle->pAWB_InitCaliParam(handle, TRUE);
	}
	if (nReturn == -1)
		ISP_ERR("Apply Unit Calibration Error: %d,%d,%d,%d,%d,%d,%d,%d,%d\n", handle->u2CaliLightNum,
			sCalibData->sGolden.u2HighRg, sCalibData->sGolden.u2HighBg, sCalibData->sGolden.u2LowRg,
			sCalibData->sGolden.u2LowBg, sCalibData->sModule.u2HighRg, sCalibData->sModule.u2HighBg,
			sCalibData->sModule.u2LowRg, sCalibData->sModule.u2LowBg);
	return nReturn;
}

static int pAWB_GetLightAreaScale(cam_awb_handle_t *handle, u8 *uAreaScale)
{
	*uAreaScale = handle->uAreaScale;
	return 0;
}

/* Makes each light area wider or higher, across the line of the light areas */
static int pAWB_SetLightAreaScale(cam_awb_handle_t *handle, u8 uAreaScale)
{
	s32 nScale;
	s32 nOffset;
	s32 UpY, DownY;
	s32 UpLeftX, UpRightX, DnLeftX, DnRightX;
	s32 nWidth, nHeight;
	s32 CenterX, CenterY;
	u8 ScaleMode;
	AWB_LIGHT_AREA *A = AwbCaliLightArea;
	const AWB_LIGHT_AREA *T;
	int i;

	if (uAreaScale > handle->uAreaScaleMax) {
		ISP_ERR("[%s] Set Area Scale Error: Scale=%d\n", __FUNCTION__, uAreaScale);
		return -1;
	}

	nScale = uAreaScale + 16;
	handle->uAreaScale = uAreaScale;
	for (i = 0; i < handle->uLightNum; i++) {
		T = &AwbLightAreaTotal[i];
		UpLeftX = A[i].P0_X;
		DnLeftX = A[i].P1_X;
		DnRightX = A[i].P2_X;
		UpRightX = A[i].P3_X;
		UpY = A[i].P0_Y;
		DownY = A[i].P1_Y;

		ScaleMode = 0;
		if (i == 0) {
			if (UpLeftX == A[1].P2_X)
				ScaleMode = 2;
			if (DownY == A[1].P0_Y)
				ScaleMode = 1;
		} else if (i == handle->uLightNum - 1) {
			if (UpLeftX == A[handle->uLightNum - 2].P2_X)
				ScaleMode = 2;
			if (DownY == A[handle->uLightNum - 2].P0_Y)
				ScaleMode = 1;
		} else {
			if (UpY == A[i - 1].P1_Y && DownY == A[i + 1].P0_Y)
				ScaleMode = 1;
			if (UpY == A[i + 1].P1_Y && DownY == A[i - 1].P0_Y)
				ScaleMode = 1;
			if (UpLeftX == A[i - 1].P3_X && UpRightX == A[i + 1].P0_X)
				ScaleMode = 2;
			if (UpLeftX == A[i + 1].P3_X && UpRightX == A[i - 1].P0_X)
				ScaleMode = 2;
		}

		if (ScaleMode == 1) {
			nWidth = T->P3_X - T->P0_X;
			CenterX = (UpLeftX + UpRightX) / 2;
			nOffset = (nWidth / 2) % 2;
			nWidth = nWidth / 2 * nScale / 16;
			UpRightX = CenterX + nWidth + nOffset;
			UpLeftX = CenterX - nWidth;

			nWidth = T->P2_X - T->P1_X;
			CenterX = (DnLeftX + DnRightX) / 2;
			nOffset = (nWidth / 2) % 2;
			nWidth = nWidth / 2 * nScale / 16;
			DnRightX = CenterX + nWidth + nOffset;
			DnLeftX = CenterX - nWidth;
		} else if (ScaleMode == 2) {
			nHeight = T->P0_Y - T->P1_Y;
			CenterY = (UpY + DownY) / 2;
			nOffset = (nHeight / 2) % 2;
			nHeight = nHeight / 2 * nScale / 16;
			UpY = CenterY + nHeight + nOffset;
			DownY = CenterY - nHeight;
		}

		pthread_mutex_lock(&handle->CmdMutex);
		if (UpRightX < UpLeftX)
			UpRightX = UpLeftX + 1;
		if (DnRightX < DnLeftX)
			DnRightX = DnLeftX + 1;
		A[i].P0_X = MIN(MAX(UpLeftX, 1), AWB_AREA_MAX);
		A[i].P0_Y = MIN(MAX(UpY, 1), AWB_AREA_MAX);
		A[i].P1_X = MIN(MAX(DnLeftX, 1), AWB_AREA_MAX);
		A[i].P1_Y = MIN(MAX(DownY, 1), AWB_AREA_MAX);
		A[i].P2_X = MIN(MAX(DnRightX, 1), AWB_AREA_MAX);
		A[i].P2_Y = MIN(MAX(DownY, 1), AWB_AREA_MAX);
		A[i].P3_X = MIN(MAX(UpRightX, 1), AWB_AREA_MAX);
		A[i].P3_Y = MIN(MAX(UpY, 1), AWB_AREA_MAX);
		pthread_mutex_unlock(&handle->CmdMutex);
	}
	handle->pLightArea = AwbCaliLightArea;
	return 0;
}

static int pAWB_GetCalibGlobalAttr(cam_awb_handle_t *handle, AWB_CALIB_GLOBAL_S *pCalibAttr)
{
	*pCalibAttr = handle->sCalibGlobalAttr;
	return 0;
}

static void pAWB_LightAreaLimit(AWB_LIGHT_AREA *pLightArea)
{
	pLightArea->P0_X = MIN(pLightArea->P0_X, AWB_AREA_MAX);
	pLightArea->P1_X = MIN(pLightArea->P1_X, AWB_AREA_MAX);
	pLightArea->P2_X = MIN(pLightArea->P2_X, AWB_AREA_MAX);
	pLightArea->P3_X = MIN(pLightArea->P3_X, AWB_AREA_MAX);
	pLightArea->P0_Y = MIN(pLightArea->P0_Y, AWB_AREA_MAX);
	pLightArea->P1_Y = MIN(pLightArea->P1_Y, AWB_AREA_MAX);
	pLightArea->P2_Y = MIN(pLightArea->P2_Y, AWB_AREA_MAX);
	pLightArea->P3_Y = MIN(pLightArea->P3_Y, AWB_AREA_MAX);
}

/*
 * Moves all light areas: the light of the given colour temperature needs the given
 * gains on this camera. The default gains of that temperature give no shift.
 *
 * SigmaStar's library never calculates the shift, so tuning files may carry gains
 * that nobody saw the effect of. The shift is therefore only applied when the
 * property awb.calib.global is 1; otherwise the gains are just stored.
 */
static int pAWB_SetCalibGlobalAttr(cam_awb_handle_t *handle, AWB_CALIB_GLOBAL_S sCalibAttr)
{
	int i;
	u16 nDefaultX, nDefaultY;
	u32 nRgain, nBgain;
	s32 nShiftX = 0, nShiftY = 0;
	AWB_CT_CURVE *pCtCurve = handle->pCtCurve;
	bool bShift = property_get_int("awb.calib.global", 0) == 1;
	int nReturn;

	if (bShift && (sCalibAttr.Rgain == 0 || sCalibAttr.Bgain == 0))
		return -1;
	if (sCalibAttr.Rgain > AWB_GAIN_MAX || sCalibAttr.Bgain > AWB_GAIN_MAX || sCalibAttr.u2RefColorTemp == 0)
		return -1;

	handle->pCtCurve = AwbCtCurve;
	nReturn = pAWB_ColorTempToXY(handle, sCalibAttr.u2RefColorTemp, &nDefaultX, &nDefaultY);
	if (bShift) {
		if (nReturn != 0) {
			handle->pCtCurve = pCtCurve;
			return -1;
		}
		nShiftX = 102400 / sCalibAttr.Rgain - nDefaultX;
		nShiftY = 102400 / sCalibAttr.Bgain - nDefaultY;
	}

	memcpy(AwbCaliLightArea, AwbLightAreaTotal, handle->uLightNum * sizeof(AWB_LIGHT_AREA));
	memcpy(AwbCaliCtCurve, AwbCtCurve, handle->uLightNum * sizeof(AWB_CT_CURVE));
	memcpy(AwbCaliSpecialArea, AwbSpecialArea, sizeof(AwbCaliSpecialArea));
	memcpy(AwbCaliLightGain, AwbLightGain, sizeof(AwbCaliLightGain));
	if (nReturn != 0)
		return -1;

	for (i = 0; i < handle->uLightNum; i++) {
		pAWB_LightAreaShift(handle, &AwbCaliLightArea[i], nShiftX, nShiftY);
		if (bShift)
			pAWB_LightAreaLimit(&AwbCaliLightArea[i]);
		nRgain = 102400 * 2 / (AwbCaliLightArea[i].P0_X + AwbCaliLightArea[i].P3_X);
		nBgain = 102400 * 2 / (AwbCaliLightArea[i].P0_Y + AwbCaliLightArea[i].P1_Y);
		AwbCaliCtCurve[i].Rgain = bShift ? MIN(nRgain, AWB_GAIN_MAX) : nRgain;
		AwbCaliCtCurve[i].Bgain = bShift ? MIN(nBgain, AWB_GAIN_MAX) : nBgain;
	}
	for (i = 0; i < AWB_SPECIAL_NUM; i++) {
		if (bShift) {
			pAWB_SpecialAreaShift(handle, &AwbCaliSpecialArea[i], nShiftX, nShiftY);
			pAWB_LightAreaLimit(&AwbCaliSpecialArea[i]);
		} else {
			pAWB_LightAreaShift(handle, &AwbCaliSpecialArea[i], 0, 0);
		}
	}

	handle->sCalibGlobalAttr = sCalibAttr;
	if (handle->uAreaScale != 0)
		handle->pAWB_SetLightAreaScale(handle, handle->uAreaScale);

	pthread_mutex_lock(&handle->CmdMutex);
	handle->pLightArea = AwbCaliLightArea;
	handle->pSpecialArea = AwbCaliSpecialArea;
	handle->pCtCurve = AwbCaliCtCurve;
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAWB_GetCtLimit(cam_awb_handle_t *handle, AWB_CT_LIMIT_ATTR_S *sCtLimit)
{
	sCtLimit->bEnable = handle->sCtLimitAttr.bEnable;
	sCtLimit->eOpType = handle->sCtLimitAttr.eOpType;
	sCtLimit->u2HighRgLimit = handle->sCtLimitAttr.u2HighRgLimit;
	sCtLimit->u2HighBgLimit = handle->sCtLimitAttr.u2HighBgLimit;
	sCtLimit->u2LowRgLimit = handle->sCtLimitAttr.u2LowRgLimit;
	sCtLimit->u2LowBgLimit = handle->sCtLimitAttr.u2LowBgLimit;
	return 0;
}

static int pAWB_SetCtLimit(cam_awb_handle_t *handle, AWB_CT_LIMIT_ATTR_S sCtLimit)
{
	if (sCtLimit.u2HighRgLimit > AWB_GAIN_MAX || sCtLimit.u2HighBgLimit > AWB_GAIN_MAX ||
	    sCtLimit.u2LowRgLimit > AWB_GAIN_MAX || sCtLimit.u2LowBgLimit > AWB_GAIN_MAX ||
	    sCtLimit.eOpType >= AWB_CT_LIMIT_NUM) {
		ISP_ERR("[%s] Set Ct Limit Error: En=%d,Type=%d,HRG=%d,HBG=%d,LRG=%d,LBG=%d\n", __FUNCTION__,
			sCtLimit.bEnable, sCtLimit.eOpType, sCtLimit.u2HighRgLimit, sCtLimit.u2HighBgLimit,
			sCtLimit.u2LowRgLimit, sCtLimit.u2LowRgLimit);
		return -1;
	}

	pthread_mutex_lock(&handle->CmdMutex);
	handle->sCtLimitAttr.bEnable = sCtLimit.bEnable;
	handle->sCtLimitAttr.eOpType = sCtLimit.eOpType;
	handle->sCtLimitAttr.u2HighRgLimit = sCtLimit.u2HighRgLimit;
	handle->sCtLimitAttr.u2HighBgLimit = sCtLimit.u2HighBgLimit;
	handle->sCtLimitAttr.u2LowRgLimit = sCtLimit.u2LowRgLimit;
	handle->sCtLimitAttr.u2LowBgLimit = sCtLimit.u2LowBgLimit;
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAWB_GetCtWeight(cam_awb_handle_t *handle, u16 u2ColorTemp, u8 uLvValue, u8 *uWeight)
{
	int ct_index;

	ct_index = pAWB_GetColorTempIndex(handle, u2ColorTemp);
	if (uLvValue >= AWB_LV_NUM) {
		ISP_ERR("[%s] Get Light Weight Error: CT=%d,LV=%d\n", __FUNCTION__, u2ColorTemp, uLvValue);
		return -1;
	}
	ct_index = MIN(ct_index, AWB_CT_NUM - 1);
	*uWeight = AwbLvWeight[ct_index][uLvValue];
	return 0;
}

static int pAWB_SetCtWeight(cam_awb_handle_t *handle, u16 u2ColorTemp, u8 uLvValue, u8 uWeight)
{
	int ct_index;

	ct_index = pAWB_GetColorTempIndex(handle, u2ColorTemp);
	if (uLvValue >= AWB_LV_NUM) {
		ISP_ERR("[%s] Set Light Weight Error: CT=%d,LV=%d,Weight=%d\n", __FUNCTION__, u2ColorTemp, uLvValue, uWeight);
		return -1;
	}
	ct_index = MIN(ct_index, AWB_CT_NUM - 1);
	AwbLvWeight[ct_index][uLvValue] = uWeight;
	return 0;
}

static int pAWB_GetLvColorTempWeight(cam_awb_handle_t *handle, u16 uLvIndex, u16 *pWeight)
{
	int i;

	if (uLvIndex < AWB_LV_NUM && pWeight != NULL) {
		for (i = 0; i < AWB_CT_NUM; i++)
			pWeight[i] = AwbLvWeight[i][uLvIndex];
		return 0;
	}
	ISP_ERR("[%s] Get Light Weight Error: LV=%d,WtAddr=0x%08x\n", __FUNCTION__, uLvIndex, (int)(intptr_t)pWeight);
	return -1;
}

static int pAWB_SetLvColorTempWeight(cam_awb_handle_t *handle, u16 uLvIndex, u16 *pWeight)
{
	int i;

	if (uLvIndex < AWB_LV_NUM && pWeight != NULL) {
		pthread_mutex_lock(&handle->CmdMutex);
		for (i = 0; i < AWB_CT_NUM; i++)
			AwbLvWeight[i][uLvIndex] = pWeight[i];
		pthread_mutex_unlock(&handle->CmdMutex);
		return 0;
	}
	ISP_ERR("[%s] Set Light Weight Error: LV=%d,WtAddr=0x%08x\n", __FUNCTION__, uLvIndex, (int)(intptr_t)pWeight);
	return -1;
}

static int pAWB_GetPreferRRatio(cam_awb_handle_t *handle, u16 uLvIndex, u16 *pRatio)
{
	int i;

	if (uLvIndex < AWB_LV_NUM && pRatio != NULL) {
		for (i = 0; i < AWB_CT_NUM; i++)
			pRatio[i] = AwbPreferenceRGain[i][uLvIndex];
		return 0;
	}
	ISP_ERR("[%s] Get Prefer R Ratio Error: LV=%d,WtAddr=0x%08x\n", __FUNCTION__, uLvIndex, (int)(intptr_t)pRatio);
	return -1;
}

static int pAWB_SetPreferRRatio(cam_awb_handle_t *handle, u16 uLvIndex, u16 *pRatio)
{
	int i;

	if (uLvIndex < AWB_LV_NUM && pRatio != NULL) {
		pthread_mutex_lock(&handle->CmdMutex);
		for (i = 0; i < AWB_CT_NUM; i++)
			AwbPreferenceRGain[i][uLvIndex] = pRatio[i];
		pthread_mutex_unlock(&handle->CmdMutex);
		return 0;
	}
	ISP_ERR("[%s] Set Prefer R Ratio Error: LV=%d,WtAddr=0x%08x\n", __FUNCTION__, uLvIndex, (int)(intptr_t)pRatio);
	return -1;
}

static int pAWB_GetPreferBRatio(cam_awb_handle_t *handle, u16 uLvIndex, u16 *pRatio)
{
	int i;

	if (uLvIndex < AWB_LV_NUM && pRatio != NULL) {
		for (i = 0; i < AWB_CT_NUM; i++)
			pRatio[i] = AwbPreferenceBGain[i][uLvIndex];
		return 0;
	}
	ISP_ERR("[%s] Get Prefer R Ratio Error: LV=%d,WtAddr=0x%08x\n", __FUNCTION__, uLvIndex, (int)(intptr_t)pRatio);
	return -1;
}

static int pAWB_SetPreferBRatio(cam_awb_handle_t *handle, u16 uLvIndex, u16 *pRatio)
{
	int i;

	if (uLvIndex < AWB_LV_NUM && pRatio != NULL) {
		pthread_mutex_lock(&handle->CmdMutex);
		for (i = 0; i < AWB_CT_NUM; i++)
			AwbPreferenceBGain[i][uLvIndex] = pRatio[i];
		pthread_mutex_unlock(&handle->CmdMutex);
		return 0;
	}
	ISP_ERR("[%s] Set Prefer R Ratio Error: LV=%d,WtAddr=0x%08x\n", __FUNCTION__, uLvIndex, (int)(intptr_t)pRatio);
	return -1;
}

static int pAWB_GetWpWeight(cam_awb_handle_t *handle, u16 *pWeight)
{
	int i;

	if (pWeight == NULL) {
		ISP_ERR("[%s] Get WpWeight Error: WtAddr=0x%08x\n", __FUNCTION__, (int)(intptr_t)pWeight);
		return -1;
	}

	pthread_mutex_lock(&handle->CmdMutex);
	for (i = 0; i < AWB_CT_NUM; i++)
		pWeight[i] = AwbWpWeight[i];
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAWB_SetWpWeight(cam_awb_handle_t *handle, u16 *pWeight)
{
	int i;

	if (pWeight == NULL) {
		ISP_ERR("[%s] Set WpWeight Error: WtAddr=0x%08x\n", __FUNCTION__, (int)(intptr_t)pWeight);
		return -1;
	}

	pthread_mutex_lock(&handle->CmdMutex);
	for (i = 0; i < AWB_CT_NUM; i++)
		AwbWpWeight[i] = pWeight[i];
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAWB_GetWBIspGain(cam_awb_handle_t *handle, AWB_ISP_GAIN *IspGain)
{
	IspGain->Rgain = handle->sCurIspGain.Rgain;
	IspGain->Grgain = handle->sCurIspGain.Grgain;
	IspGain->Gbgain = handle->sCurIspGain.Gbgain;
	IspGain->Bgain = handle->sCurIspGain.Bgain;
	return 0;
}

static int pAWB_GetColorTemp(cam_awb_handle_t *handle, u16 *ColorTemp)
{
	if (handle->u2ColorTemp > handle->u2HighCT)
		*ColorTemp = handle->u2HighCT;
	else if (handle->u2ColorTemp <= handle->u2LowCT)
		*ColorTemp = handle->u2LowCT;
	else
		*ColorTemp = handle->u2ColorTemp;
	return 0;
}

/* The more the picture is above equal red, green and blue, the more it looks like infrared light */
static int pAWB_GetDayNightSwitchIndex(cam_awb_handle_t *handle, s32 *DayNightSwitchIndex)
{
	int x, y;
	int position_index = 0;
	int offset_y = (handle->u2SubSampleY - 1) * AWB_STATIS_W;
	s32 RGmBASE, BGmBASE;

	*DayNightSwitchIndex = 0;
	for (y = 0; y < AWB_STATIS_H; y += handle->u2SubSampleY) {
		for (x = 0; x < AWB_STATIS_W; x += handle->u2SubSampleX) {
			RGmBASE = AwbRGBGRatioStatis[position_index].u4rg_ratio - 100;
			BGmBASE = AwbRGBGRatioStatis[position_index].u4bg_ratio - 100;
			if ((RGmBASE > 0 && BGmBASE > 0) || (RGmBASE < 0 && BGmBASE < 0))
				*DayNightSwitchIndex += RGmBASE + BGmBASE;
			position_index += handle->u2SubSampleX;
		}
		position_index += offset_y;
	}
	return 0;
}

static inline void pAWB_ShowApiParameters(cam_awb_handle_t *handle)
{
	int i, j;

	if (handle->uDbgApi != 1)
		return;

	ISP_VERBOSE("[AWB_Manual]: u2Rgain=%d,u2Grgain=%d,u2Gbgain=%d,u2Bgain=%d,CtrlMode=%d,Mode=%d\n",
		    handle->sMwbAttr.u2Rgain, handle->sMwbAttr.u2Grgain, handle->sMwbAttr.u2Gbgain,
		    handle->sMwbAttr.u2Bgain, handle->eAwbCtrlMode, handle->eAwbMode);
	ISP_VERBOSE("[AWB_Streh]: RG=%d, BG=%d\n", handle->uRGStrength, handle->uBGStrength);
	ISP_VERBOSE("[AWB_Limit]: EN=%d,Type=%d,HRg=%d,HBg=%d,LRg=%d,LBg=%d,HCT=%d,LCT=%d\n",
		    handle->sCtLimitAttr.bEnable, handle->sCtLimitAttr.eOpType, handle->sCtLimitAttr.u2HighRgLimit,
		    handle->sCtLimitAttr.u2HighBgLimit, handle->sCtLimitAttr.u2LowRgLimit,
		    handle->sCtLimitAttr.u2LowBgLimit, handle->u2HighCT, handle->u2LowCT);
	ISP_VERBOSE("[AWB_Calib]: OP=%d,Rgain=%d,Bgain=%d,RefCT=%d,AreaScale=%d\n", handle->eAwbOpMode,
		    handle->sCalibGlobalAttr.Rgain, handle->sCalibGlobalAttr.Bgain,
		    handle->sCalibGlobalAttr.u2RefColorTemp, handle->uAreaScale);
	ISP_VERBOSE("[AWB_User]: CnvgThd=%d, ALG=%d,UserEN=%d\n", handle->u2CnvgThd, handle->eAwbAlgMode,
		    handle->bEnableUserArea);
	for (i = 0; i < AWB_USER_NUM; i++)
		ISP_VERBOSE("[AWB_Aera%d]: RG=%d,BG=%d,Size=%d,Exd=%d\n", i, handle->sUserArea[i].u2WhiteRgain,
			    handle->sUserArea[i].u2WhiteBgain, handle->sUserArea[i].uAreaSize,
			    handle->sUserArea[i].bExclude);
	ISP_VERBOSE("[AWB_CtWeight]:\n");
	for (i = 0; i < handle->uLightNum; i++) {
		for (j = 0; j < AWB_LV_NUM; j++)
			ISP_VERBOSE("%d,", AwbLvWeight[i][j]);
		ISP_VERBOSE("\n");
	}
	property_set_int("awb.debug.test.api", 0);
}

/* In low light each block of the statistics takes more pixels */
static inline int pAWB_SetBlockValidSize(cam_awb_handle_t *handle)
{
	ISP_AWB_WIN sAwbWin;
	bool bSet = FALSE;

	if (handle->u4LvValue > handle->u2LowLuxThd) {
		if (handle->u2StatisBlkValidX != 4 || handle->u2StatisBlkValidY != 2) {
			handle->u2StatisBlkValidX = 4;
			handle->u2StatisBlkValidY = 2;
			bSet = TRUE;
		}
	} else {
		if (handle->u2StatisBlkValidX != handle->u2StatisBlkValidLowLuxX ||
		    handle->u2StatisBlkValidY != handle->u2StatisBlkValidLowLuxY) {
			handle->u2StatisBlkValidX = handle->u2StatisBlkValidLowLuxX;
			handle->u2StatisBlkValidY = handle->u2StatisBlkValidLowLuxY;
			bSet = TRUE;
		}
	}

	if (bSet) {
		sAwbWin.u2BlkVaild_x = handle->u2StatisBlkValidX;
		sAwbWin.u2BlkVaild_y = handle->u2StatisBlkValidY;
		sAwbWin.u2BlkNum_x = AWB_STATIS_W;
		sAwbWin.u2BlkNum_y = AWB_STATIS_H;
		handle->isp_hal->pHal_AWB_SetWin(handle->isp_hal, sAwbWin);
		if (handle->uDbgLevel >= 2 && handle->uDbgLevel <= 3)
			ISP_VERBOSE("[AWB_%d] set block valid size: %d, %d, %d, %d\n", (int)handle->u4SyncFrameCnt,
				    sAwbWin.u2BlkNum_x, sAwbWin.u2BlkNum_y, sAwbWin.u2BlkVaild_x, sAwbWin.u2BlkVaild_y);
	}
	return 0;
}

static int pAWB_StateMachineCB(cam_awb_handle_t *awbhandle)
{
	bool bAwbEnable, bMwbEnable;
	u32 nMwbRgain, nMwbBgain;

	bAwbEnable = property_get_int("awb.debug.awb_enable", 1);
	awbhandle->u4SyncFrameCnt = awbhandle->isp_hal->FrameState->u4FrameCnt;
	if (awbhandle->bDoInitFrameCnt == TRUE) {
		awbhandle->u4InitFrameCnt = awbhandle->u4SyncFrameCnt;
		awbhandle->bDoInitFrameCnt = FALSE;
	}
	bMwbEnable = property_get_int("awb.debug.mwb_enable", 0);
	nMwbRgain = property_get_int("awb.debug.mwb_rgain", 1024);
	nMwbBgain = property_get_int("awb.debug.mwb_bgain", 1024);

	if (awbhandle->sensor == NULL) {
		awbhandle->eAwbState = AWB_SM_STOP;
		ISP_ERR("pAWB_StateMachine--  sensor == NULL\n");
	}

	pthread_mutex_lock(&awbhandle->CmdMutex);
	awbhandle->uDbgLevel = property_get_int("awb.debug.level", 0);
	awbhandle->u4IntervalFrameCount = property_get_int("awb.debug.interval_count", 1);
	if (awbhandle->u4IntervalFrameCount == 0)
		awbhandle->u4IntervalFrameCount = 1;

	if (awbhandle->uDbgLevel == 5)
		pAWB_Profiling(0, "pAWB_StateMachineCB");

	if (awbhandle->u4LvValue <= awbhandle->u2LowLuxThd && awbhandle->bEnableAvgRGB) {
		AlgoMgr_GetAvgRGB((AlgoAvgRGB *)AwbIspStatis);
		if (awbhandle->uDbgLevel == 8)
			ISP_VERBOSE("Using AE AvgRGB Lv = %d\n", (int)awbhandle->u4LvValue);
	} else {
		pAWB_SetBlockValidSize(awbhandle);
		awbhandle->isp_hal->pHal_AWB_GetStats(awbhandle->isp_hal, AwbIspStatis, AWB_STATIS_W * AWB_STATIS_H);
	}
	pAWB_CheckIRoff(awbhandle);
	pAWB_GetStatisticsExt(awbhandle);

	switch (awbhandle->eAwbState) {
	case AWB_SM_START:
		awbhandle->eAwbStateCurrent = AWB_SM_START;
		pAWB_InitGain(awbhandle);
		awbhandle->eAwbState = AWB_SM_CAL;
		break;
	case AWB_SM_CAL:
		awbhandle->eAwbStateCurrent = AWB_SM_CAL;
		if (awbhandle->eAwbOpMode == AWB_OP_SUM) {
			pAWB_CalcSumGain(awbhandle);
		} else {
			if (awbhandle->ae == NULL)
				ISP_ERR("pAWB_StateMachine--  ae == NULL\n");
			else
				awbhandle->u4LvValue = awbhandle->ae->pAE_GetCurLV(awbhandle->ae);

			if (bAwbEnable == 1) {
				pAWB_Process(awbhandle);
			} else if (bMwbEnable == 1) {
				awbhandle->sApplyGain.Rgain = nMwbRgain;
				awbhandle->sApplyGain.Bgain = nMwbBgain;
				awbhandle->pAWB_ApplyGain(awbhandle);
				ISP_VERBOSE("[AWB] Debug MWB Rgain=%d,Bgain=%d\n", (int)nMwbRgain, (int)nMwbBgain);
			}
		}
		if (awbhandle->uDbgApi == 2) {
			if (awbhandle->u4SyncFrameCnt % 100 < 4)
				ISP_LOG("[AWB_Manual] Auto Mode Go\n");
		}
		break;
	case AWB_SM_MANUAL:
		awbhandle->eAwbStateCurrent = AWB_SM_MANUAL;
		pAWB_ManualGain(awbhandle);
		if (awbhandle->uDbgApi == 2)
			ISP_LOG("[AWB_Manual] Manual Mode Done\n");
		awbhandle->eAwbState = AWB_SM_PAUSE;
		break;
	case AWB_SM_NIGHT:
		awbhandle->eAwbStateCurrent = AWB_SM_NIGHT;
		pAWB_NightGain(awbhandle);
		if (awbhandle->uDbgApi == 2)
			ISP_LOG("[AWB_Manual] Night Mode Done\n");
		awbhandle->eAwbState = AWB_SM_PAUSE;
		break;
	case AWB_SM_STOP:
		awbhandle->eAwbStateCurrent = AWB_SM_STOP;
		break;
	case AWB_SM_PAUSE:
		awbhandle->eAwbStateCurrent = AWB_SM_PAUSE;
		break;
	case AWB_SM_RESUME:
		awbhandle->eAwbStateCurrent = AWB_SM_RESUME;
		awbhandle->eAwbState = AWB_SM_CAL;
		break;
	case AWB_SM_END:
		awbhandle->eAwbStateCurrent = AWB_SM_END;
		break;
	}

	if (awbhandle->uDbgLevel == 5)
		pAWB_Profiling(1, "pAWB_StateMachineCB");

	awbhandle->uDbgApi = property_get_int("awb.debug.test.api", 0);
	pAWB_ShowApiParameters(awbhandle);
	awbhandle->u4ProcessFrameCount++;
	pthread_mutex_unlock(&awbhandle->CmdMutex);
	return 0;
}

static int pAWB_StateMachine(cam_awb_handle_t *awbhandle)
{
	return 0;
}

static int pAWB_SetControlMode(cam_awb_handle_t *handle, u16 mode)
{
	if (mode >= AWB_CONTROL_NUM) {
		ISP_ERR("[%s] No support mode!!\n", __FUNCTION__);
		return -1;
	}

	if (mode == AWB_CONTROL_OFF) {
		handle->pAWB_Disable(handle);
	} else if (mode == AWB_CONTROL_AUTO) {
		if (handle->eAwbCtrlMode == AWB_CONTROL_OFF)
			handle->pAWB_Enable(handle);
		else
			handle->pAWB_SetMode(handle, AWB_MODE_AUTO);
	} else if (mode == AWB_CONTROL_MANUAL) {
		handle->pAWB_SetMode(handle, AWB_MODE_MANUAL);
	} else {
		handle->pAWB_SetScene(handle, mode - AWB_CONTROL_AUTO);
		handle->pAWB_SetMode(handle, AWB_MODE_MANUAL);
	}
	handle->eAwbCtrlMode = mode;

	if (handle->uDbgApi == 2)
		ISP_LOG("[%s] CtrlMode=%d,SceneMode=%d,Mode=%d\n", __FUNCTION__, handle->eAwbCtrlMode,
			handle->eAwbSceneMode, handle->eAwbMode);
	return 0;
}

static int pAWB_GetControlMode(cam_awb_handle_t *handle, u16 *mode)
{
	*mode = handle->eAwbCtrlMode;
	return 0;
}

static int pAWB_GetCTStatistics(cam_awb_handle_t *handle, u16 *u2Width, u16 *u2Height, u16 *pStatisX, u16 *pStatisY)
{
	int x, y;
	int index = 0;
	int ssidx;
	u32 rg_ratio, bg_ratio;

	if (pStatisX == NULL || pStatisY == NULL)
		return -1;

	*u2Width = MIN(AWB_STATIS_W / handle->u2SubSampleX, 64);
	*u2Height = AWB_STATIS_H / handle->u2SubSampleY;

	pthread_mutex_lock(&handle->CmdMutex);
	for (y = 0; y < *u2Height; y++) {
		ssidx = y * AWB_STATIS_W;
		for (x = 0; x < *u2Width; x++) {
			rg_ratio = 0;
			bg_ratio = 0;
			if (pAWB_PixelValid(handle, &AwbIspStatis[ssidx]) && AwbIspStatis[ssidx].uAvgG != 0) {
				rg_ratio = AwbIspStatis[ssidx].uAvgR * 100 / AwbIspStatis[ssidx].uAvgG;
				bg_ratio = AwbIspStatis[ssidx].uAvgB * 100 / AwbIspStatis[ssidx].uAvgG;
			}
			pStatisX[index] = rg_ratio;
			pStatisY[index] = bg_ratio;
			index++;
			ssidx += handle->u2SubSampleX;
		}
	}
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAWB_SetCalibrationData(cam_awb_handle_t *handle, u32 *pData, u16 data_length)
{
	return 0;
}

static int pAWB_GetDebugInfo(cam_awb_handle_t *handle, void *pDbgInfo)
{
	return 0;
}

static int pAWB_SetDebugInfoByItem(cam_awb_handle_t *handle, void *pDbgBuf, u32 u4Item)
{
	u16 control_mode = 0;

	switch (u4Item) {
	case DBG_AWB_CALI_PREGAIN:
		cameraParseDebugInfoByItem(pDbgBuf, 1, u4Item, &handle->asCaliGain[0].Rgain);
		break;
	case DBG_AWB_MODE_CONTROL:
		cameraParseDebugInfoByItem(pDbgBuf, 1, u4Item, &control_mode);
		handle->pAWB_SetControlMode(handle, control_mode);
		break;
	default:
		break;
	}
	return 0;
}

static int pAWB_GetDebugInfoByItem(cam_awb_handle_t *handle, void *pDbgBuf, u32 u4Item)
{
	pthread_mutex_lock(&handle->CmdMutex);
	switch (u4Item) {
	case DBG_AWB_CALI_PREGAIN:
		cameraFillDebugBuffer(pDbgBuf, u4Item, &handle->asCaliGain[0].Rgain);
		break;
	case DBG_AWB_MODE_CONTROL:
		cameraFillDebugBuffer(pDbgBuf, u4Item, &handle->eAwbCtrlMode);
		break;
	default:
		break;
	}
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static inline void pAWB_CreateLightArea(cam_awb_handle_t *handle, AWB_LIGHT_AREA *pLightArea, u16 *pColorTemp)
{
	int i;

	s32 nRgain, nBgain;

	for (i = 0; i < AWB_CT_NUM; i++) {
		handle->pLightArea[i].P0_X = pLightArea[i].P0_X;
		handle->pLightArea[i].P0_Y = pLightArea[i].P0_Y;
		handle->pLightArea[i].P1_X = pLightArea[i].P1_X;
		handle->pLightArea[i].P1_Y = pLightArea[i].P1_Y;
		handle->pLightArea[i].P2_X = pLightArea[i].P2_X;
		handle->pLightArea[i].P2_Y = pLightArea[i].P2_Y;
		handle->pLightArea[i].P3_X = pLightArea[i].P3_X;
		handle->pLightArea[i].P3_Y = pLightArea[i].P3_Y;
		handle->pCtCurve[i].ColorTemp = pColorTemp[i];

		nRgain = 102400 * 2 / (pLightArea[i].P0_X + pLightArea[i].P3_X);
		nBgain = 102400 * 2 / (pLightArea[i].P0_Y + pLightArea[i].P1_Y);
		handle->pCtCurve[i].Rgain = nRgain;
		handle->pCtCurve[i].Bgain = nBgain;
	}
}

static int pAWB_GetParamFromCfg(cam_awb_handle_t *handle)
{
	int i;
	AWB_LIGHT_AREA pAwbLightArea[AWB_CT_NUM];
	u16 pColorTemp[AWB_CT_NUM];
	u16 calibArray[9];

	cfg_getcfgbyenum(DBG_AWB_CALI_PREGAIN, calibArray);
	handle->u2CaliLightNum = calibArray[0];
	for (i = 0; i < 4; i++) {
		handle->asCaliGain[i].Rgain = calibArray[i * 2 + 1];
		handle->asCaliGain[i].Bgain = calibArray[i * 2 + 2];
	}

	cfg_getcfgbyenum(DBG_AWB_LIGHT_EXTRA, handle->pSpecialArea);
	cfg_getcfgbyenum(DBG_AWB_LIGHT_CT, pAwbLightArea);
	cfg_getcfgbyenum(DBG_AWB_COLOR_TEMP, pColorTemp);
	pAWB_CreateLightArea(handle, pAwbLightArea, pColorTemp);

	cfg_getcfgbyenum(DBG_AWB_LIGHT_START, &handle->uLightStart);
	cfg_getcfgbyenum(DBG_AWB_LIGHT_END, &handle->uLightEnd);
	handle->u2HighCT = handle->pCtCurve[handle->uLightStart].ColorTemp;
	handle->u2LowCT = handle->pCtCurve[handle->uLightEnd].ColorTemp;

	cfg_getcfgbyenum(DBG_AWB_LIGHT_WEIGHT, AwbLvWeight);
	cfg_getcfgbyenum(DBG_AWB_DEFAULT_RATIO, AwbDefaultGainPercent);
	cfg_getcfgbyenum(DBG_AWB_PERFER_R_RATIO, AwbPreferenceRGain);
	cfg_getcfgbyenum(DBG_AWB_PERFER_B_RATIO, AwbPreferenceBGain);
	cfg_getcfgbyenum(DBG_AWB_PRESET_GAIN, handle->pPresetGain);
	cfg_getcfgbyenum(DBG_AWB_PURECOLOR_CFG, AwbPureColorCfg);
	cfg_getcfgbyenum(DBG_AWB_LUM_MAX, &handle->u2LumMax);
	cfg_getcfgbyenum(DBG_AWB_LUM_MIN, &handle->u2LumMin);
	cfg_getcfgbyenum(DBG_AWB_COUNT_THD, &handle->u2CountThd);
	cfg_getcfgbyenum(DBG_AWB_SPEED, &handle->u2Speed);
	cfg_getcfgbyenum(DBG_AWB_CONV_THD, &handle->u2CnvgThd);
	cfg_getcfgbyenum(DBG_AWB_CONV_OUT_THD, &handle->u2CnvgOutThd);
	if (handle->u2CnvgOutThd < handle->u2CnvgThd)
		handle->u2CnvgOutThd = handle->u2CnvgThd + 32;
	cfg_getcfgbyenum(DBG_AWB_AREA_USER_MAX, &handle->u2AreaSizeMax);
	cfg_getcfgbyenum(DBG_AWB_AREA_SCALE_MAX, &handle->uAreaScaleMax);
	cfg_getcfgbyenum(DBG_AWB_MIX_THIRD_THD, &handle->uMixThirdThd);
	cfg_getcfgbyenum(DBG_AWB_LOW_LUX_THD, &handle->u2LowLuxThd);
	cfg_getcfgbyenum(DBG_AWB_LOW_LUX_BLK_X, &handle->u2StatisBlkValidLowLuxX);
	if (handle->u2StatisBlkValidLowLuxX < 4)
		handle->u2StatisBlkValidLowLuxX = 10;
	cfg_getcfgbyenum(DBG_AWB_LOW_LUX_BLK_Y, &handle->u2StatisBlkValidLowLuxY);
	if (handle->u2StatisBlkValidLowLuxY < 4)
		handle->u2StatisBlkValidLowLuxY = 8;

	memcpy(AwbCaliLightArea, AwbLightAreaTotal, handle->uLightNum * sizeof(AWB_LIGHT_AREA));
	memcpy(AwbCaliSpecialArea, AwbSpecialArea, sizeof(AwbCaliSpecialArea));
	memcpy(AwbCaliLightGain, AwbLightGain, sizeof(AwbCaliLightGain));

	handle->pAWB_InitCaliParam(handle, FALSE);
	handle->bForceUpdate = TRUE;
	return 0;
}

static int pAWB_SetParamToCfg(cam_awb_handle_t *handle)
{
	u8 set_value;
	u16 calibArray[9];
	int i;

	pthread_mutex_lock(&handle->CmdMutex);
	cfg_setcfgbyenum(DBG_AWB_STATISTICS_W, &handle->u2StatisW);
	cfg_setcfgbyenum(DBG_AWB_STATISTICS_H, &handle->u2StatisH);
	cfg_setcfgbyenum(DBG_AWB_STATISTICS, AwbIspStatis);

	calibArray[0] = handle->u2CaliLightNum;
	for (i = 0; i < 4; i++) {
		calibArray[i * 2 + 1] = handle->asCaliGain[i].Rgain;
		calibArray[i * 2 + 2] = handle->asCaliGain[i].Bgain;
	}
	cfg_setcfgbyenum(DBG_AWB_CALI_PREGAIN, calibArray);
	cfg_setcfgbyenum(DBG_AWB_LIGHT_START, &handle->uLightStart);
	cfg_setcfgbyenum(DBG_AWB_LIGHT_END, &handle->uLightEnd);
	cfg_setcfgbyenum(DBG_AWB_LIGHT_CT, handle->pLightArea);
	cfg_setcfgbyenum(DBG_AWB_LIGHT_EXTRA, handle->pSpecialArea);
	cfg_setcfgbyenum(DBG_AWB_COUNT_THD, &handle->u2CountThd);
	cfg_setcfgbyenum(DBG_AWB_SPEED, &handle->u2Speed);
	cfg_setcfgbyenum(DBG_AWB_CONV_THD, &handle->u2CnvgThd);
	cfg_setcfgbyenum(DBG_AWB_CONV_OUT_THD, &handle->u2CnvgOutThd);
	cfg_setcfgbyenum(DBG_AWB_LOW_LUX_THD, &handle->u2LowLuxThd);
	cfg_setcfgbyenum(DBG_AWB_LOW_LUX_BLK_X, &handle->u2StatisBlkValidLowLuxX);
	cfg_setcfgbyenum(DBG_AWB_LOW_LUX_BLK_Y, &handle->u2StatisBlkValidLowLuxY);
	cfg_setcfgbyenum(DBG_AWB_IMAGE_GAIN, &handle->sCurIspGain);
	cfg_setcfgbyenum(DBG_AWB_GAIN, handle->asLightGain);
	set_value = handle->u2SpecialCase;
	cfg_setcfgbyenum(DBG_AWB_SPC, &set_value);
	cfg_setcfgbyenum(DBG_AWB_FIRST_LIGHT, &handle->uLightFirst);
	cfg_setcfgbyenum(DBG_AWB_SECOND_LIGHT, &handle->uLightSecond);
	cfg_setcfgbyenum(DBG_AWB_PRE_FIRST_LIGHT, &handle->uPreLightFirst);
	cfg_setcfgbyenum(DBG_AWB_PRE_SECOND_LIGHT, &handle->uPreLightSecond);
	cfg_setcfgbyenum(DBG_AWB_LVVALUE, &handle->u4LvValue);
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pAWB_SaveStatisToFile(cam_awb_handle_t *handle, char *param)
{
	char filename[128];
	char line[64] = "Rsample,Gsample,Bsample,blk_x,blk_y\n";
	int i, j;
	int idx;
	int length;
	FILE *fd;

	if (*param == '\0')
		return 0;

	param[strlen(param) - 1] = '\0';
	sprintf(filename, "%s/%s", "/tmp", param);
	printf("Save Awb Statistics to %s file\n", filename);
	fd = IspSysFOpen(filename, "a+t");
	if (!fd) {
		printf("Open %s fail\n", filename);
		return 0;
	}

	length = strlen(line) + 1;
	line[length - 2] = '\r';
	line[length - 1] = '\n';
	fwrite(line, 1, length, fd);
	for (i = 0; i < AWB_STATIS_H; i++) {
		for (j = 0; j < AWB_STATIS_W; j++) {
			idx = i * AWB_STATIS_W + j;
			sprintf(line, "%d,%d,%d,%d,%d\n", AwbIspStatis[idx].uAvgR, AwbIspStatis[idx].uAvgG,
				AwbIspStatis[idx].uAvgB, j, i);
			if (idx < 10) {
				printf("%s", line);
				printf("%d,%d,%d\n", AwbIspStatis[idx].uAvgR, AwbIspStatis[idx].uAvgG,
				       AwbIspStatis[idx].uAvgB);
			}
			length = strlen(line) + 1;
			line[length - 2] = '\r';
			line[length - 1] = '\n';
			fwrite(line, 1, length, fd);
		}
	}
	IspSysFClose(fd);
	printf("Save %s success!\n", filename);
	return 0;
}

static inline int pAWB_SaveAeAvgStatisToFile(cam_awb_handle_t *handle, char *param)
{
	AlgoMgr_GetAvgRGB((AlgoAvgRGB *)AwbIspStatis);
	pAWB_SaveStatisToFile(handle, param);
	return 0;
}

static inline int pAWB_SaveDefaultCfg(cam_awb_handle_t *handle)
{
	u16 calibArray[9];
	char cfile_name[128];
	file_t *fhandler;

	pthread_mutex_lock(&handle->CmdMutex);
	calibArray[0] = 2;
	calibArray[1] = AwbLightGain[1].Rgain;
	calibArray[2] = AwbLightGain[1].Bgain;
	calibArray[3] = AwbLightGain[1].Rgain;
	calibArray[4] = AwbLightGain[1].Bgain;
	calibArray[5] = AwbLightGain[4].Rgain;
	calibArray[6] = AwbLightGain[4].Bgain;
	calibArray[7] = AwbLightGain[4].Rgain;
	calibArray[8] = AwbLightGain[4].Bgain;
	cfg_setcfgbyenum(DBG_AWB_CALI_PREGAIN, calibArray);
	cfg_setcfgbyenum(DBG_AWB_LIGHT_CT, AwbLightAreaTotal);
	cfg_setcfgbyenum(DBG_AWB_LIGHT_EXTRA, AwbSpecialArea);
	cfg_setcfgbyenum(DBG_AWB_DEFAULT_RATIO, AwbDefaultGainPercent);
	cfg_setcfgbyenum(DBG_AWB_PERFER_R_RATIO, AwbPreferenceRGain);
	cfg_setcfgbyenum(DBG_AWB_PERFER_B_RATIO, AwbPreferenceBGain);
	cfg_setcfgbyenum(DBG_AWB_PRESET_GAIN, AwbLightGain);
	cfg_setcfgbyenum(DBG_AWB_LUM_MAX, &handle->u2LumMax);
	cfg_setcfgbyenum(DBG_AWB_LUM_MIN, &handle->u2LumMin);
	cfg_setcfgbyenum(DBG_AWB_COUNT_THD, &handle->u2CountThd);
	cfg_setcfgbyenum(DBG_AWB_SPEED, &handle->u2Speed);
	pthread_mutex_unlock(&handle->CmdMutex);

	filemgr_get_file_path_name(&g_file_mgr, 1, cfile_name);
	ISP_LOG("[%s] Sensor Cfg File Name: %s\n", __FUNCTION__, cfile_name);
	filemgr_set_file(&g_file_mgr, 7, "awb_temp.cfg");
	filemgr_get_file_path_name(&g_file_mgr, 7, cfile_name);
	fhandler = ispcfg_open(cfile_name, 2);
	ISP_LOG("[%s] Open %s\n", __FUNCTION__, cfile_name);
	if (fhandler) {
		ISP_LOG("[%s] Open File success\n", __FUNCTION__);
		ispcfg_flush(fhandler);
		ISP_LOG("[%s] Flush File\n", __FUNCTION__);
		ispcfg_close(fhandler);
		ISP_LOG("[%s] Save Done\n", __FUNCTION__);
	} else {
		ISP_LOG("[%s] Open File fail\n", __FUNCTION__);
	}
	return 0;
}

static void pAWB_GetDebugLevel(cam_awb_handle_t *handle)
{
	handle->uDbgLevel = property_get_int("awb.debug.level", 0);
}

static void pAWB_SetDebugParam(cam_awb_handle_t *handle)
{
	u32 u4Value;

	handle->uDbgPrefer = property_get_int("awb.debug.prefer.enable", 0);
	if (handle->uDbgPrefer == 1) {
		u4Value = property_get_int("awb.debug.prefer.rgstrh", 128);
		if (u4Value > 0 && u4Value < 256)
			handle->uRGStrength = u4Value;
		u4Value = property_get_int("awb.debug.prefer.bgstrh", 128);
		if (u4Value > 0 && u4Value < 256)
			handle->uBGStrength = u4Value;
		ISP_VERBOSE("[AWB] Debug Prefer RG=%d, BG=%d\n", handle->uRGStrength, handle->uBGStrength);
	}
}

/* Colour temperature of a gain between the entries of the curve: from blue up to 5000 K, else from red */
static inline u16 pAWB_CalcColorTemp(cam_awb_handle_t *handle, AWB_GAIN sAwbGain)
{
	const AWB_CT_CURVE *curve = handle->pCtCurve;
	u32 color_temp;
	s32 gain_offset, gain_total;
	s32 ct_total;
	int index;

	if (handle->uLightFirst <= AWB_CT_5000K) {
		for (index = 0; index < handle->uLightNum; index++) {
			if (sAwbGain.Bgain <= curve[index].Bgain)
				break;
		}
	} else {
		for (index = 0; index < handle->uLightNum; index++) {
			if (sAwbGain.Rgain >= curve[index].Rgain)
				break;
		}
	}

	if (index == handle->uLightNum) {
		color_temp = curve[index - 1].ColorTemp;
	} else if (index == 0) {
		color_temp = curve[0].ColorTemp;
	} else {
		if (handle->uLightFirst <= AWB_CT_5000K) {
			gain_total = curve[index].Bgain - curve[index - 1].Bgain;
			gain_offset = curve[index].Bgain - sAwbGain.Bgain;
		} else {
			gain_total = curve[index - 1].Rgain - curve[index].Rgain;
			gain_offset = sAwbGain.Rgain - curve[index].Rgain;
		}
		ct_total = curve[index - 1].ColorTemp - curve[index].ColorTemp;
		color_temp = curve[index].ColorTemp;
		if (gain_total != 0)
			color_temp += ct_total * gain_offset / gain_total;
	}
	color_temp = (color_temp + handle->u2ColorTempUnit / 2) / handle->u2ColorTempUnit * handle->u2ColorTempUnit;
	return color_temp;
}

/* A menu on the console to try the functions above */
static void pAWB_TESTPIN(cam_awb_handle_t *handle)
{
	static char buffer[512];
	const char delimiters[4] = " ,\t";
	const char *option_token[] = {
		"get operation mode", "set operation mode", "get isp statistics", "apply gain", "luminance threshold",
		"count threshold", "get converge speed", "set converge speed", "get gain", "set scene mode",
		"get scene mode", "set control mode", "get control mode", "get state", "start", "stop", "pause", "resume",
		"trigger once", "get debug info", "save statistics to file", "save ae statistics to file",
		"save param to cfg file", "get param from cfg file", "save default cfg to file", "calibration init",
		"get user awb attr", "set user awb attr", "get user mwb attr", "set user mwb attr", "test color temp",
		"get wb info", "color temp to xy", "get ct limit", "set ct limit", "get ct high low", "set ct high low",
		"get user extra area", "set user extra area", "get global calibration", "set global calibration",
		"get gain strength", "set gain strength", "test light weight", "test global calibration", "test area scale",
		"exit", NULL,
	};
	TESTPIN_t strTestParams;
	char (*p)[32] = strTestParams.u8Params;
	char *subopts;
	u32 opt;
	int i, j, k;
	int idx;
	int result;
	u16 u2Data;
	u8 uData;
	AWB_ATTR_S sTestAwbAttr;
	MWB_ATTR_S sTestMwbAttr;
	AWB_GAIN sAwbGain;
	AWB_ISP_GAIN sTestIspGain;
	AWB_CT_LIMIT_ATTR_S sTestCtLimit;
	AWB_EXTRA_LT_S sTestExtraAttr;
	AWB_CALIB_GLOBAL_S sTestCalibGlobal;
	u16 color_temp;
	u16 nRGratio, nBGratio;
	u16 nHighCT, nLowCT;

	while (1) {
		memset(buffer, 0, sizeof(buffer));
		memset(&strTestParams, 0, sizeof(strTestParams));

		ISP_LOG("-------AWB available command-------\n");
		for (i = 0; option_token[i]; i++)
			ISP_LOG("[%d] %s\n", i, option_token[i]);
		ISP_LOG("Choice> ");

		if (!fgets(buffer, 256, stdin))
			return;
		subopts = strtok(buffer, delimiters);
		if (!subopts)
			continue;
		opt = strtol(subopts, NULL, 10);
		ISP_LOG("\nAWB Test Case: %d with params: ", (int)opt);
		if (opt <= 46) {
			while (strTestParams.u4NumParams < 16 && (subopts = strtok(NULL, delimiters))) {
				snprintf(p[strTestParams.u4NumParams], sizeof(p[0]), "%s", subopts);
				strTestParams.u4NumParams++;
				ISP_LOG("%s ", p[strTestParams.u4NumParams - 1]);
			}
		} else {
			opt = 46;
		}
		ISP_LOG("\n");

		switch (opt) {
		default:
			ISP_LOG("Awb Op Mode: %d\n", handle->eAwbOpMode);
			break;
		case 1:
			handle->pAWB_SetOpMode(handle, strtol(p[0], NULL, 10));
			ISP_LOG("Set Awb Op Mode: %d\n", handle->eAwbOpMode);
			break;
		case 2:
			handle->pAWB_Disable(handle);
			handle->isp_hal->pHal_AWB_GetStats(handle->isp_hal, AwbIspStatis, AWB_STATIS_W * AWB_STATIS_H);
			ISP_LOG("================AWB Statistics===================\n");
			for (i = 0; i < AWB_STATIS_H; i++) {
				for (j = 0; j < AWB_STATIS_W; j++) {
					idx = i * AWB_STATIS_W + j;
					ISP_LOG("%d,%d,%d,%d,%d\n", AwbIspStatis[idx].uAvgR, AwbIspStatis[idx].uAvgG,
						AwbIspStatis[idx].uAvgB, j, i);
				}
			}
			ISP_LOG("=================================================\n");
			handle->pAWB_Enable(handle);
			break;
		case 3:
			handle->sApplyGain.Rgain = strtol(p[0], NULL, 10);
			handle->sApplyGain.Bgain = strtol(p[1], NULL, 10);
			handle->pAWB_ApplyGain(handle);
			break;
		case 4:
			handle->u2LumMax = strtol(p[0], NULL, 10);
			handle->u2LumMin = strtol(p[1], NULL, 10);
			ISP_LOG("Set Awb luminance Max: %d, Min: %d\n", handle->u2LumMax, handle->u2LumMin);
			break;
		case 5:
			handle->u2CountThd = strtol(p[0], NULL, 10);
			ISP_LOG("Set Awb count threshold: %d\n", handle->u2CountThd);
			break;
		case 6:
			handle->pAWB_GetConvergeSpeed(handle, &u2Data);
			ISP_LOG("Get Awb speed: %d, %d\n", u2Data, handle->u2Speed);
			break;
		case 7:
			handle->pAWB_SetConvergeSpeed(handle, strtol(p[0], NULL, 10));
			ISP_LOG("Set Awb speed: %d\n", handle->u2Speed);
			break;
		case 8:
			ISP_LOG("Awb Rgain: %d, Gain: %d, Bgain: %d\n", (int)handle->sApplyGain.Rgain,
				(int)handle->sApplyGain.Ggain, (int)handle->sApplyGain.Bgain);
			ISP_LOG("Awb Rgain: 0x%04x, Gain: 0x%04x, Bgain: 0x%04x\n", (int)handle->sApplyGain.Rgain,
				(int)handle->sApplyGain.Ggain, (int)handle->sApplyGain.Bgain);
			break;
		case 9:
			handle->pAWB_SetScene(handle, strtol(p[0], NULL, 10));
			ISP_LOG("Set Awb scene Mode: %d\n", handle->eAwbSceneMode);
			break;
		case 10:
			ISP_LOG("Awb scene mode: %d\n", handle->eAwbSceneMode);
			break;
		case 11:
			handle->pAWB_SetControlMode(handle, strtol(p[0], NULL, 10));
			ISP_LOG("Awb Set control mode: %d\n", handle->eAwbCtrlMode);
			break;
		case 12:
			handle->pAWB_GetControlMode(handle, &u2Data);
			ISP_LOG("Awb Getcontrol mode: %d, %d\n", u2Data, handle->eAwbCtrlMode);
			break;
		case 13:
			ISP_LOG("Awb state: %d\n", handle->eAwbState);
			break;
		case 14:
			handle->pAWB_Enable(handle);
			break;
		case 15:
			handle->pAWB_Disable(handle);
			break;
		case 16:
			handle->pAWB_Pause(handle);
			break;
		case 17:
			handle->pAWB_Resume(handle);
			break;
		case 18:
			pthread_mutex_lock(&handle->isp_hal->MutexAWBDone);
			pthread_cond_broadcast(&handle->isp_hal->CondAWBDone);
			pthread_mutex_unlock(&handle->isp_hal->MutexAWBDone);
			break;
		case 19:
			ISP_LOG("Rgain= %d,Bgain= %d,FirstLT= %d,SecondLT= %d\n", (int)handle->sCurGain.Rgain,
				(int)handle->sCurGain.Bgain, handle->uLightFirst, handle->uLightSecond);
			ISP_LOG("Light Count\n");
			for (i = 0; i < 6; i++)
				ISP_LOG("%d,", (int)handle->sLightCount[i].u4Count);
			ISP_LOG("\n");
			ISP_LOG("Special Count\n");
			for (i = 0; i < AWB_SPECIAL_NUM; i++)
				ISP_LOG("%d,", (int)handle->sSpecialCount[i].u4Count);
			ISP_LOG("\n");
			ISP_LOG("NoFoundCount= %d,TotalCount= %d\n", (int)handle->u4NoFoundCount, (int)handle->u4TotalCount);
			ISP_LOG("Algo Debug Gain\n");
			for (i = 0; i < AWB_GAIN_TYPE_NUM; i++)
				ISP_LOG("DebugGain %d= %d,%d\n", i, handle->asLightGain[i].Rgain, handle->asLightGain[i].Bgain);
			ISP_LOG("\n");
			break;
		case 20:
			pAWB_SaveStatisToFile(handle, p[0]);
			break;
		case 21:
			pAWB_SaveAeAvgStatisToFile(handle, p[0]);
			break;
		case 22:
			break;
		case 23:
			pAWB_GetParamFromCfg(handle);
			break;
		case 24:
			pAWB_SaveDefaultCfg(handle);
			break;
		case 25:
			handle->pAWB_InitCaliParam(handle, FALSE);
			break;
		case 26:
			handle->pAWB_GetAwbAttr(handle, &sTestAwbAttr);
			ISP_LOG("Get Awb Attr Speed = %d\n", sTestAwbAttr.u2Speed);
			break;
		case 27:
			handle->pAWB_GetAwbAttr(handle, &sTestAwbAttr);
			sTestAwbAttr.u2Speed = strtol(p[0], NULL, 10);
			result = handle->pAWB_SetAwbAttr(handle, &sTestAwbAttr);
			ISP_LOG("Set Awb Attr Speed = %d, %d,%d\n", result, handle->sAwbAttr.u2Speed, handle->u2Speed);
			break;
		case 28:
			handle->pAWB_GetMwbAttr(handle, &sTestMwbAttr);
			ISP_LOG("Get Mwb Attr Gain = %d,%d,%d,%d\n", sTestMwbAttr.u2Rgain, sTestMwbAttr.u2Grgain,
				sTestMwbAttr.u2Gbgain, sTestMwbAttr.u2Bgain);
			break;
		case 29:
			sTestMwbAttr.u2Rgain = strtol(p[0], NULL, 10);
			sTestMwbAttr.u2Grgain = strtol(p[1], NULL, 10);
			sTestMwbAttr.u2Gbgain = strtol(p[2], NULL, 10);
			sTestMwbAttr.u2Bgain = strtol(p[3], NULL, 10);
			result = handle->pAWB_SetMwbAttr(handle, &sTestMwbAttr);
			ISP_LOG("Set Mwb Attr result = %d, Gain = %d,%d,%d,%d\n", result, handle->sMwbAttr.u2Rgain,
				handle->sMwbAttr.u2Grgain, handle->sMwbAttr.u2Gbgain, handle->sMwbAttr.u2Bgain);
			break;
		case 30:
			for (i = 512; i < 4096; i++) {
				sAwbGain.Rgain = i;
				sAwbGain.Ggain = 1024;
				sAwbGain.Bgain = 4608 - i;
				color_temp = pAWB_CalcColorTemp(handle, sAwbGain);
				ISP_LOG("test color Rgain = %d, temp = %d\n", i, color_temp);
			}
			break;
		case 31:
			handle->pAWB_GetColorTemp(handle, &color_temp);
			handle->pAWB_GetWBIspGain(handle, &sTestIspGain);
			ISP_LOG("Awb Info: Rgain=%d, Grgain=%d, Gbgain=%d, Bgain=%d, CT=%d\n", (int)sTestIspGain.Rgain,
				(int)sTestIspGain.Grgain, (int)sTestIspGain.Gbgain, (int)sTestIspGain.Bgain, color_temp);
			break;
		case 32:
			for (i = 2000; i < 9000; i += 100) {
				pAWB_ColorTempToXY(handle, i, &nRGratio, &nBGratio);
				ISP_LOG("CT to XY: CT = %d, X=%d, Y=%d,\n", i, nRGratio, nBGratio);
			}
			break;
		case 33:
			pAWB_GetCtLimit(handle, &sTestCtLimit);
			ISP_LOG("Get CT Limit: EN=%d,Type=%d,HRg=%d,HBg=%d,LRg=%d,LBg=%d\n", sTestCtLimit.bEnable,
				sTestCtLimit.eOpType, sTestCtLimit.u2HighRgLimit, sTestCtLimit.u2HighBgLimit,
				sTestCtLimit.u2LowRgLimit, sTestCtLimit.u2LowBgLimit);
			break;
		case 34:
			sTestCtLimit.bEnable = strtol(p[0], NULL, 10);
			sTestCtLimit.eOpType = strtol(p[1], NULL, 10);
			sTestCtLimit.u2HighRgLimit = strtol(p[2], NULL, 10);
			sTestCtLimit.u2HighBgLimit = strtol(p[3], NULL, 10);
			sTestCtLimit.u2LowRgLimit = strtol(p[4], NULL, 10);
			sTestCtLimit.u2LowBgLimit = strtol(p[5], NULL, 10);
			pAWB_SetCtLimit(handle, sTestCtLimit);
			ISP_LOG("Set CT Limit: EN=%d,Type=%d,HRg=%d,HBg=%d,LRg=%d,LBg=%d\n", handle->sCtLimitAttr.bEnable,
				handle->sCtLimitAttr.eOpType, handle->sCtLimitAttr.u2HighRgLimit,
				handle->sCtLimitAttr.u2HighBgLimit, handle->sCtLimitAttr.u2LowRgLimit,
				handle->sCtLimitAttr.u2LowBgLimit);
			break;
		case 35:
			pAWB_GetCtHighLow(handle, &nHighCT, &nLowCT);
			ISP_LOG("Get CT HighLow: H=%d,L=%d\n", nHighCT, nLowCT);
			break;
		case 36:
			nHighCT = strtol(p[0], NULL, 10);
			nLowCT = strtol(p[1], NULL, 10);
			pAWB_SetCtHighLow(handle, nHighCT, nLowCT);
			ISP_LOG("Set CT HighLow: H=%d,L=%d\n", handle->u2HighCT, handle->u2LowCT);
			break;
		case 37:
			pAWB_GetUserExtraArea(handle, &sTestExtraAttr);
			ISP_LOG("Get User Extra: En=%d\n", sTestExtraAttr.bEnable);
			for (i = 0; i < AWB_USER_NUM; i++)
				ISP_LOG("User Extra[%d]: %d,%d,%d,%d\n", i, sTestExtraAttr.pUserArea[i].bExclude,
					sTestExtraAttr.pUserArea[i].u2WhiteRgain, sTestExtraAttr.pUserArea[i].u2WhiteBgain,
					sTestExtraAttr.pUserArea[i].uAreaSize);
			break;
		case 38:
			memset(&sTestExtraAttr, 0, sizeof(sTestExtraAttr));
			sTestExtraAttr.bEnable = TRUE;
			sTestExtraAttr.pUserArea[0].bExclude = TRUE;
			sTestExtraAttr.pUserArea[0].u2WhiteRgain = 3200;
			sTestExtraAttr.pUserArea[0].u2WhiteBgain = 1600;
			sTestExtraAttr.pUserArea[0].uAreaSize = 16;
			pAWB_SetUserExtraArea(handle, sTestExtraAttr);
			break;
		case 39:
			pAWB_GetCalibGlobalAttr(handle, &sTestCalibGlobal);
			ISP_LOG("Get Calib Global: CT=%d, RG=%d, BG=%d\n", sTestCalibGlobal.u2RefColorTemp,
				sTestCalibGlobal.Rgain, sTestCalibGlobal.Bgain);
			break;
		case 40:
			sTestCalibGlobal.u2RefColorTemp = strtol(p[0], NULL, 10);
			sTestCalibGlobal.Rgain = strtol(p[1], NULL, 10);
			sTestCalibGlobal.Bgain = strtol(p[2], NULL, 10);
			pAWB_SetCalibGlobalAttr(handle, sTestCalibGlobal);
			break;
		case 41:
			ISP_LOG("Get Gain Strength: RG=%d, BG=%d\n", handle->uRGStrength, handle->uBGStrength);
			break;
		case 42:
			handle->uRGStrength = strtol(p[0], NULL, 10);
			handle->uBGStrength = strtol(p[1], NULL, 10);
			ISP_LOG("Set Gain Strength: RG=%d, BG=%d\n", handle->uRGStrength, handle->uBGStrength);
			break;
		case 43:
			for (i = 1000; i < 10000; i += 500) {
				for (j = 0; j < AWB_LV_NUM; j++) {
					for (k = 0; k < 200; k += 10) {
						pAWB_SetCtWeight(handle, i, j, k);
						result = pAWB_GetCtWeight(handle, i, j, &uData);
						if (uData != k)
							ISP_LOG("Test Ct Weight Error: %d, %d\n", result, uData);
					}
				}
			}
			break;
		case 44:
			for (i = 1000; i < 10000; i += 500) {
				for (j = 256; j < 4096; j += 256) {
					for (k = 256; k < 4096; k += 256) {
						sTestCalibGlobal.u2RefColorTemp = i;
						sTestCalibGlobal.Rgain = j;
						sTestCalibGlobal.Bgain = k;
						pAWB_SetCalibGlobalAttr(handle, sTestCalibGlobal);
					}
				}
			}
			break;
		case 45:
			for (i = 0; i <= 16; i++)
				pAWB_SetLightAreaScale(handle, i);
			break;
		case 46:
			return;
		}
	}
}

static inline void pAWB_InitFuncPtr(cam_awb_handle_t *handle)
{
	handle->pAWB_TESTPIN = pAWB_TESTPIN;
	handle->pAWB_SetApiState = pAWB_SetApiState;
	handle->pAWB_GetApiState = pAWB_GetApiState;
	handle->pAWB_SetApiMode = pAWB_SetApiMode;
	handle->pAWB_GetApiMode = pAWB_GetApiMode;
	handle->pAWB_SetMode = pAWB_SetMode;
	handle->pAWB_GetOpMode = pAWB_GetOpMode;
	handle->pAWB_SetOpMode = pAWB_SetOpMode;
	handle->pAWB_SetScene = pAWB_SetScene;
	handle->pAWB_SetFastMode = pAWB_SetFastMode;
	handle->pAWB_SetAWBWin = pAWB_SetAWBWin;
	handle->pAWB_SetConvergeSpeed = pAWB_SetConvergeSpeed;
	handle->pAWB_GetConvergeSpeed = pAWB_GetConvergeSpeed;
	handle->pAWB_WaitAWBStable = pAWB_WaitAWBStable;
	handle->pAWB_isConverged = pAWB_isConverged;
	handle->pAWB_IsStable = pAWB_IsStable;
	handle->pAWB_SetControlMode = pAWB_SetControlMode;
	handle->pAWB_GetControlMode = pAWB_GetControlMode;
	handle->pAWB_GetLockStatus = pAWB_GetLockStatus;
	handle->pAWB_GetLockSupport = pAWB_GetLockSupport;
	handle->pAWB_SetCheckingIROff = pAWB_SetCheckingIROff;
	handle->pAWB_Pause = pAWB_Pause;
	handle->pAWB_Resume = pAWB_Resume;
	handle->pAWB_Enable = pAWB_Enable;
	handle->pAWB_Disable = pAWB_Disable;
	handle->pAWB_GetSMState = pAWB_GetSMState;
	handle->pAWB_GetStatistics = pAWB_GetStatistics;
	handle->pAWB_Process = pAWB_Process;
	handle->pAWB_CalcSumGain = pAWB_CalcSumGain;
	handle->pAWB_StateMachine = pAWB_StateMachine;
	handle->pAWB_StateMachineCB = pAWB_StateMachineCB;
	handle->pAWB_InitParameters = pAWB_InitParameters;
	handle->pAWB_InitCaliParam = pAWB_InitCaliParam;
	handle->pAWB_SetGain = pAWB_SetGain;
	handle->pAWB_GetGain = pAWB_GetGain;
	handle->pAWB_ApplyGain = pAWB_ApplyGain;
	handle->pAWB_SetCalibrationData = pAWB_SetCalibrationData;
	handle->pAWB_GetConvergeThd = pAWB_GetConvergeThd;
	handle->pAWB_SetConvergeThd = pAWB_SetConvergeThd;
	handle->pAWB_SetAllGain = pAWB_SetAllGain;
	handle->pAWB_GetAwbAttr = pAWB_GetAwbAttr;
	handle->pAWB_SetAwbAttr = pAWB_SetAwbAttr;
	handle->pAWB_GetMwbAttr = pAWB_GetMwbAttr;
	handle->pAWB_SetMwbAttr = pAWB_SetMwbAttr;
	handle->pAWB_GetColorTemp = pAWB_GetColorTemp;
	handle->pAWB_GetDayNightSwitchIndex = pAWB_GetDayNightSwitchIndex;
	handle->pAWB_GetGainStrength = pAWB_GetGainStrength;
	handle->pAWB_SetGainStrength = pAWB_SetGainStrength;
	handle->pAWB_GetWBIspGain = pAWB_GetWBIspGain;
	handle->pAWB_GetLightAreaScale = pAWB_GetLightAreaScale;
	handle->pAWB_SetLightAreaScale = pAWB_SetLightAreaScale;
	handle->pAWB_GetCalibGlobalAttr = pAWB_GetCalibGlobalAttr;
	handle->pAWB_SetCalibGlobalAttr = pAWB_SetCalibGlobalAttr;
	handle->pAWB_GetUserExtraArea = pAWB_GetUserExtraArea;
	handle->pAWB_SetUserExtraArea = pAWB_SetUserExtraArea;
	handle->pAWB_GetAwbAlgType = pAWB_GetAwbAlgType;
	handle->pAWB_SetAwbAlgType = pAWB_SetAwbAlgType;
	handle->pAWB_GetCtHighLow = pAWB_GetCtHighLow;
	handle->pAWB_SetCtHighLow = pAWB_SetCtHighLow;
	handle->pAWB_GetCtLimit = pAWB_GetCtLimit;
	handle->pAWB_SetCtLimit = pAWB_SetCtLimit;
	handle->pAWB_GetCtWeight = pAWB_GetCtWeight;
	handle->pAWB_SetCtWeight = pAWB_SetCtWeight;
	handle->pAWB_GetCTCalibParam = pAWB_GetCTCalibParam;
	handle->pAWB_SetCTCalibParam = pAWB_SetCTCalibParam;
	handle->pAWB_GetUnitCalibGain = pAWB_GetUnitCalibGain;
	handle->pAWB_DoUnitCalibration = pAWB_DoUnitCalibration;
	handle->pAWB_ApplyUnitCalibration = pAWB_ApplyUnitCalibration;
	handle->pAWB_VerifyUnitCalibration = pAWB_VerifyUnitCalibration;
	handle->pAWB_GetCTStatistics = pAWB_GetCTStatistics;
	handle->pAWB_GetLvColorTempWeight = pAWB_GetLvColorTempWeight;
	handle->pAWB_SetLvColorTempWeight = pAWB_SetLvColorTempWeight;
	handle->pAWB_GetPreferRRatio = pAWB_GetPreferRRatio;
	handle->pAWB_SetPreferRRatio = pAWB_SetPreferRRatio;
	handle->pAWB_GetPreferBRatio = pAWB_GetPreferBRatio;
	handle->pAWB_SetPreferBRatio = pAWB_SetPreferBRatio;
	handle->pAWB_GetWpWeight = pAWB_GetWpWeight;
	handle->pAWB_SetWpWeight = pAWB_SetWpWeight;
	handle->release = awb_handle_release;
	handle->pAWB_GetDebugInfo = pAWB_GetDebugInfo;
	handle->pAWB_SetDebugInfoByItem = pAWB_SetDebugInfoByItem;
	handle->pAWB_GetDebugInfoByItem = pAWB_GetDebugInfoByItem;
	handle->pAWB_GetParamFromCfg = pAWB_GetParamFromCfg;
	handle->pAWB_SetParamToCfg = pAWB_SetParamToCfg;
	handle->pAWB_GetDebugLevel = pAWB_GetDebugLevel;
	handle->pAWB_SetDebugParam = pAWB_SetDebugParam;
}

u32 awb_handle_init(void *handle, isp_hal_handle_t *isp_hal, cam_ae_handle_t *ae, camsensor_handle_t *sensor)
{
	int rc;

	pthread_mutex_lock(&gOpenCloseBarrier);
	awbsingleton = IspSysCalloc(1, sizeof(cam_awb_handle_t));
	if (!awbsingleton) {
		pthread_mutex_unlock(&gOpenCloseBarrier);
		return -1;
	}
	pthread_mutex_init(&awbsingleton->CmdMutex, NULL);
	pthread_cond_init(&awbsingleton->CmdCond, NULL);
	awbsingleton->isp_hal = isp_hal;
	awbsingleton->ae = ae;
	awbsingleton->sensor = sensor;
	pAWB_InitFuncPtr(awbsingleton);
	pAWB_InitParameters(awbsingleton);

	if (awbsingleton->sensor && awbsingleton->sensor->isp_type != CAMSENSOR_ISP_SOC) {
		rc = awbsingleton->isp_hal->pHal_RegCallback(awbsingleton->isp_hal, ISP_CB_AWB, ISP_CB_FUNC,
							     awbsingleton->pAWB_StateMachineCB, awbsingleton);
		if (rc != 0) {
			ISP_ERR("[%s] Cannot register ISP_CB_AWB\n", __FUNCTION__);
			IspSysFree(awbsingleton);
			awbsingleton = NULL;
			pthread_mutex_unlock(&gOpenCloseBarrier);
			return -1;
		}
	}
	*(cam_awb_handle_t **)handle = awbsingleton;
	pthread_mutex_unlock(&gOpenCloseBarrier);
	return 0;
}

u32 awb_handle_release(struct __cam_awb_handle_t *handle)
{
	pthread_mutex_lock(&gOpenCloseBarrier);
	if (handle->sensor && handle->sensor->isp_type != CAMSENSOR_ISP_SOC) {
		handle->pAWB_SetMode(handle, AWB_MODE_MANUAL);
		handle->isp_hal->pHal_UnRegCallback(handle->isp_hal, ISP_CB_AWB, handle->pAWB_StateMachineCB);
	}
	if (awbsingleton) {
		IspSysFree(awbsingleton);
		awbsingleton = NULL;
	}
	pthread_mutex_unlock(&gOpenCloseBarrier);
	return 0;
}
