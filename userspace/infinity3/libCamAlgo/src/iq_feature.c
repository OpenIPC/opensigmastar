/*
 * The luminance curve: defog (contrast enhancement by the histogram) and
 * dynamic range compression.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "camlog.h"
#include "isp_log.h"
#include "algo_mgr.h"
#include "ae_utility.h"
#include "iq_feature.h"
#include "RawUtils.h"
#include "isp_sys_api.h"

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define CLAMP(x, min, max) MIN(MAX(x, min), max)
#define ABS(x) ((x) < 0 ? -(x) : (x))

#define CURVE_NUM 64
#define HIST_NUM 256

#define WDR_DBG_DEFOG_API 1
#define WDR_DBG_DRC_API 2
#define WDR_DBG_DRC 3
#define WDR_DBG_DEFOG 4

#define DLC_DBG(handle, ...) \
	do { \
		if ((handle)->wdr.u8DbgLev == WDR_DBG_DRC || (handle)->wdr.u8DbgLev == WDR_DBG_DEFOG) \
			ISP_DBG(__VA_ARGS__); \
	} while (0)

s32 getIntpLevel(s32 in_a, s32 in_b, s32 in_val, s32 out_a, s32 out_b)
{
	s32 val = (in_val - in_a) * (out_b - out_a) / (in_b - in_a) + out_a;

	if (out_a > out_b)
		return CLAMP(val, out_b, out_a);
	return CLAMP(val, out_a, out_b);
}

int msGetAverageLuminous(FEATURE_IQ *handle, int g_wLumiAverageTemp, int g_wLumiTotalCount)
{
	int avg;

	if (g_wLumiTotalCount == 0)
		return 0;
	avg = (g_wLumiAverageTemp * 256 + g_wLumiTotalCount / 2) / g_wLumiTotalCount;
	return MIN(avg, 255);
}

/* The average of an empty part is 0. */
static inline u32 part_avg(u32 sum, u32 num)
{
	return num ? sum / num : 0;
}

int Get_DLCInfo_from_Histogram(FEATURE_IQ *handle, u16 ucYAvgN, u16 *g_wLumaHistogram32H_reg, u32 *dwHistogramAreaSum,
			       u32 *dwSumBelowAvg, u32 *dwSumAboveAvg, u32 *dwYLftAvg, u32 *dwYRtAvg)
{
	u32 i, num, sum;

	dwHistogramAreaSum[0] = g_wLumaHistogram32H_reg[0];
	for (i = 1; i < HIST_NUM; i++)
		dwHistogramAreaSum[i] = dwHistogramAreaSum[i - 1] + g_wLumaHistogram32H_reg[i];

	if (dwHistogramAreaSum[HIST_NUM - 1] == 0) {
		DLC_DBG(handle, "[%s] === Error !!! === Hitogram is 0\n", __FUNCTION__);
		DLC_DBG(handle, "[%s] === Error !!! === Hitogram is 0\n", __FUNCTION__);
		DLC_DBG(handle, "[%s] === Error !!! === Hitogram is 0\n", __FUNCTION__);
		return -1;
	}

	num = 0;
	sum = 0;
	for (i = 0; i <= ucYAvgN; i++) {
		if (i == ucYAvgN)
			continue;
		num += g_wLumaHistogram32H_reg[i];
		sum += i * g_wLumaHistogram32H_reg[i];
	}
	*dwSumBelowAvg = num;
	*dwYLftAvg = part_avg(sum, num);

	num = 0;
	sum = 0;
	for (i = ucYAvgN; i < HIST_NUM; i++) {
		num += g_wLumaHistogram32H_reg[i];
		sum += i * g_wLumaHistogram32H_reg[i];
	}
	*dwSumAboveAvg = num;
	*dwYRtAvg = part_avg(sum, num);

	DLC_DBG(handle, "[%s] dwSumBelowAvg = %d\n", __FUNCTION__, (int)*dwSumBelowAvg);
	DLC_DBG(handle, "[%s] dwYLftAvg = %d\n", __FUNCTION__, (int)*dwYLftAvg);
	DLC_DBG(handle, "[%s] dwSumAboveAvg = %d\n", __FUNCTION__, (int)*dwSumAboveAvg);
	DLC_DBG(handle, "[%s] dwYRtAvg = %d\n", __FUNCTION__, (int)*dwYRtAvg);
	return 0;
}

/* Equalize the parts below and above the average separately. */
void GetBiHistogram(FEATURE_IQ *handle, u32 dwSumBelowAvg, u32 dwSumAboveAvg, u32 ucYAvgN, u32 *dwHistogramAreaSum,
		    u32 *dwDLCCurve)
{
	u32 i, avg;

	if (dwSumBelowAvg == 0 || dwSumAboveAvg == 0) {
		/* The curve is left as it is. */
		for (i = 0; i < 32; i++)
			dwHistogramAreaSum[i] = (i + 1) * 32;
		DLC_DBG(handle, "[%s] === Error !!! === Hitogram is 0\n", __FUNCTION__);
		DLC_DBG(handle, "[%s] === Error !!! === Hitogram is 0\n", __FUNCTION__);
		DLC_DBG(handle, "[%s] === Error !!! === Hitogram is 0\n", __FUNCTION__);
		return;
	}

	avg = ucYAvgN * 1024 / 255;
	for (i = 0; i < HIST_NUM; i++) {
		if (i < ucYAvgN)
			dwHistogramAreaSum[i] = (s32)((dwHistogramAreaSum[i] * 256 + (dwSumBelowAvg >> 1)) /
						      dwSumBelowAvg * avg) / 256;
		else
			dwHistogramAreaSum[i] = avg + (s32)(((dwHistogramAreaSum[i] - dwSumBelowAvg) * 256 +
							     (dwSumAboveAvg >> 1)) / dwSumAboveAvg * (1024 - avg)) / 256;
	}
	for (i = 0; i < CURVE_NUM; i++)
		dwDLCCurve[i] = dwHistogramAreaSum[i * 4];
}

/* How much of the change is kept, by how far the curve is from a straight line. */
void msDlcGetStrengthScore(FEATURE_IQ *handle, u32 *dwDLCCurve, u8 ucSepPoint, u32 dwYLftAvg, u32 dwYRtAvg,
			   u16 *uwBelowScore, u16 *uwAboveScore)
{
	StuDlc_FinetuneParamaters1 *dlc = &handle->wdr.g_DlcParameters;
	u32 pos, range;
	s32 diff;
	u16 score;

	pos = ((dwYLftAvg + 1) & 0xff) >> 2;
	diff = dwDLCCurve[pos] - (pos * 16 + 8);
	diff = ABS(diff);
	range = dwDLCCurve[ucSepPoint];
	if (range == 0)
		range = 1;
	score = ((u32)diff << 8) / range;
	if (score > dlc->ucLMaxThreshold) {
		*uwBelowScore = dlc->ucLMinCorrection;
	} else if (score < dlc->ucLMinThreshold) {
		*uwBelowScore = dlc->ucLMaxCorrection;
	} else {
		diff = dlc->ucLMaxThreshold - dlc->ucLMinThreshold;
		*uwBelowScore = (u16)(dlc->ucLMinCorrection * (score - dlc->ucLMinThreshold) +
				      dlc->ucLMaxCorrection * (dlc->ucLMaxThreshold - score)) / MAX(diff, 1);
	}

	pos = ((dwYRtAvg + 1) & 0xff) >> 2;
	diff = dwDLCCurve[pos] - (pos * 16 + 8);
	diff = ABS(diff);
	range = dwDLCCurve[CURVE_NUM - 1] - dwDLCCurve[ucSepPoint];
	if (range == 0)
		range = 1;
	score = ((u32)diff << 8) / range;
	if (score > dlc->ucRMaxThreshold) {
		*uwAboveScore = dlc->ucRMinCorrection;
	} else if (score < dlc->ucRMinThreshold) {
		*uwAboveScore = dlc->ucRMaxCorrection;
	} else {
		diff = dlc->ucRMaxThreshold - dlc->ucRMinThreshold;
		*uwAboveScore = (u16)(dlc->ucRMinCorrection * (score - dlc->ucRMinThreshold) +
				      dlc->ucRMaxCorrection * (dlc->ucRMaxThreshold - score)) / MAX(diff, 1);
	}
}

void GetLeftRightMinSlop(FEATURE_IQ *handle, u8 ucSepPoint, u32 *dwDLCCurve, u16 *uwHistogramSlopRatioL,
			 u16 *uwHistogramSlopRatioH)
{
	u32 dwHistogramDlcSlop[66];
	u32 slop;
	u8 i;

	for (i = 0; i <= CURVE_NUM; i++) {
		if (i == 0)
			dwHistogramDlcSlop[i] = dwDLCCurve[0] * 256 / 8;
		else if (i == CURVE_NUM)
			dwHistogramDlcSlop[i] = (1024 - dwDLCCurve[CURVE_NUM - 1]) * 256 / 8;
		else
			dwHistogramDlcSlop[i] = (dwDLCCurve[i] - dwDLCCurve[i - 1]) * 256 / 16;

		slop = MAX(dwHistogramDlcSlop[i], 257) - 256;
		slop = (handle->wdr.g_DlcParameters.ucDlcHistogramLimitCurve[i] * 512 + (slop >> 1)) / slop;
		dwHistogramDlcSlop[i] = MIN(slop, 0xffff);
	}

	*uwHistogramSlopRatioL = 256;
	*uwHistogramSlopRatioH = 256;
	for (i = 0; i <= ucSepPoint; i++)
		if ((u16)dwHistogramDlcSlop[i] <= *uwHistogramSlopRatioL)
			*uwHistogramSlopRatioL = dwHistogramDlcSlop[i];
	for (i = ucSepPoint; i <= CURVE_NUM; i++)
		if ((u16)dwHistogramDlcSlop[i] <= *uwHistogramSlopRatioH)
			*uwHistogramSlopRatioH = dwHistogramDlcSlop[i];
}

/* Made for a curve of 16 points; the caller does not use the result. */
void LowPassDLCCurve(FEATURE_IQ *handle, u32 *dwDLCCurve, u32 *dwDLCResult)
{
	u8 i;

	for (i = 0; i < CURVE_NUM; i++) {
		if (i == 0)
			dwDLCResult[0] = (dwDLCCurve[0] * 5 + dwDLCCurve[1] + 4) >> 3;
		else if (i == 15)
			dwDLCResult[15] = (dwDLCCurve[14] + dwDLCCurve[15] * 5 + 1024 * 2 + 4) >> 3;
		else
			dwDLCResult[i] = (dwDLCCurve[i - 1] + dwDLCCurve[i] * 6 + dwDLCCurve[i + 1] + 4) >> 3;
	}
}

/* Bring the curve nearer to a straight line, by the scores of both parts. */
void LimitBiHistogram(FEATURE_IQ *handle, u8 ucYAvgN, u32 *dwDLCCurve, u32 dwYLftAvg, u32 dwYRtAvg, u32 *dwDLCResult)
{
	u16 uwLeftCutScore = 128;
	u16 uwRightCutScore = 128;
	u16 uwHistogramSlopRatioL = 0;
	u16 uwHistogramSlopRatioH = 0;
	u8 ucSepPoint = ABS(ucYAvgN - 2) >> 2;
	u32 line;
	u16 i;

	msDlcGetStrengthScore(handle, dwDLCCurve, ucSepPoint, dwYLftAvg, dwYRtAvg, &uwLeftCutScore, &uwRightCutScore);
	GetLeftRightMinSlop(handle, ucSepPoint, dwDLCCurve, &uwHistogramSlopRatioL, &uwHistogramSlopRatioH);
	/* The slopes are not used. */
	uwHistogramSlopRatioL = uwLeftCutScore;
	uwHistogramSlopRatioH = uwRightCutScore;

	for (i = 0; i < CURVE_NUM; i++) {
		line = i * 16 + 8;
		if (i > ucSepPoint) {
			if (dwDLCCurve[i] > line)
				dwDLCCurve[i] = line + ((uwHistogramSlopRatioH * (dwDLCCurve[i] - line) + 128) >> 8);
			else if (handle->wdr.g_DlcParameters.ucAllowLoseContrast)
				dwDLCCurve[i] = line - ((uwHistogramSlopRatioH * (line - dwDLCCurve[i]) + 128) >> 8);
			else
				dwDLCCurve[i] = line;
		} else {
			if (dwDLCCurve[i] <= line)
				dwDLCCurve[i] = line - ((uwHistogramSlopRatioL * (line - dwDLCCurve[i]) + 128) >> 8);
			else if (handle->wdr.g_DlcParameters.ucAllowLoseContrast)
				dwDLCCurve[i] = line + ((uwHistogramSlopRatioL * (dwDLCCurve[i] - line) + 128) >> 8);
			else
				dwDLCCurve[i] = line;
		}
	}
	LowPassDLCCurve(handle, dwDLCCurve, dwDLCResult);
}

int msDlcHandler_EnhanceContrast(FEATURE_IQ *handle, u8 ucYAvg, unsigned short *g_wLumaHistogram32H_reg, s16 *g_ucTable)
{
	u32 dwHistogramAreaSum[HIST_NUM];
	u32 dwDLCCurve[66];
	u32 g_uwDLCResult[66];
	u32 dwSumBelowAvg = 0;
	u32 dwSumAboveAvg = 0;
	u32 dwYLftAvg = 0;
	u32 dwYRtAvg = 0;
	u8 i;

	dwDLCCurve[CURVE_NUM] = 0;
	memset(handle->wdr.g_DlcParameters.ucDlcHistogramLimitCurve, 80,
	       sizeof(handle->wdr.g_DlcParameters.ucDlcHistogramLimitCurve));
	handle->wdr.g_DlcParameters.ucAllowLoseContrast = 1;

	if (ucYAvg > 0 && ucYAvg < 255) {
		if (Get_DLCInfo_from_Histogram(handle, ucYAvg, g_wLumaHistogram32H_reg, dwHistogramAreaSum,
					       &dwSumBelowAvg, &dwSumAboveAvg, &dwYLftAvg, &dwYRtAvg) != 0)
			return -1;
		GetBiHistogram(handle, dwSumBelowAvg, dwSumAboveAvg, ucYAvg, dwHistogramAreaSum, dwDLCCurve);
		LimitBiHistogram(handle, ucYAvg, dwDLCCurve, dwYLftAvg, dwYRtAvg, g_uwDLCResult);
		for (i = 0; i < CURVE_NUM; i++)
			g_ucTable[i + 1] = dwDLCCurve[i] * 1023 >> 10;
	} else {
		/* Only the first 16 of the 64 points, and one place too early. */
		for (i = 0; i < 16; i++)
			g_ucTable[i] = i * 16 + 8;
	}
	return 0;
}

/* Per cent of the picture in the darkest 12 of 256 steps. */
u32 DRC_GetHistDarkPartResult(FEATURE_IQ *handle, stuWDRIF_WDRPara *structLumaHistogram32H)
{
	u32 sum = 0;
	int i;

	for (i = 0; i < 12; i++)
		sum += structLumaHistogram32H->in_LumaHistogram[i];
	return sum * 100 / MAX(structLumaHistogram32H->in_total_pixel_count_reg, 1);
}

/* The distance between the averages of the darker and the brighter half. */
u32 DRC_GetHistContrastResult(FEATURE_IQ *handle, stuWDRIF_WDRPara *structLumaHistogram32H)
{
	u32 *hist_x = IspSysCalloc(HIST_NUM, sizeof(u32));
	u32 dark = 0, bright = 0, contrast;
	u32 num = 1;
	u32 avg, i;

	for (i = 0; i < HIST_NUM; i++)
		hist_x[i] = i;

	for (avg = 0; avg < HIST_NUM; avg++) {
		if (num + structLumaHistogram32H->in_LumaHistogram[avg] > structLumaHistogram32H->in_total_pixel_count_reg >> 1) {
			dark = (dark << 4) / num;
			break;
		}
		dark += hist_x[avg] * structLumaHistogram32H->in_LumaHistogram[avg];
		num += structLumaHistogram32H->in_LumaHistogram[avg];
	}

	if (avg + 1 < HIST_NUM) {
		num = 1;
		for (i = avg + 1; i < HIST_NUM; i++) {
			bright += hist_x[i] * structLumaHistogram32H->in_LumaHistogram[i];
			num += structLumaHistogram32H->in_LumaHistogram[i];
		}
		bright = (bright << 4) / num;
	}

	contrast = bright >= dark ? (bright - dark) >> 4 : 0;
	if (handle->wdr.u8DbgLev == WDR_DBG_DRC)
		ISP_DBG("[%s] = dark:%d, bright:%d, avg:%d, const:%d\n", __FUNCTION__, (int)(dark >> 4), (int)(bright >> 4),
			(int)avg, (int)contrast);
	IspSysFree(hist_x);
	return contrast;
}

/* Black and white level on the scale of 0 to 1023; the video range is 16 to 235. */
#define LEVEL_TO_VIDEO(x) ((x) * 219 / 255 + 16)
#define LEVEL_VIDEO_MAX 876

/* The curve that makes everything brighter. */
void DRC_Calc_UpCurve(FEATURE_IQ *handle)
{
	u32 white = handle->wdr.drc_api.u32WhiteLevel;
	u32 black = handle->wdr.drc_api.u32BlackLevel;
	int range, base;
	u32 i;

	if (handle->wdr.YUVRange == 1) {
		white = LEVEL_TO_VIDEO(white);
		black = LEVEL_TO_VIDEO(black);
		white = MIN(white, LEVEL_VIDEO_MAX);
		black = MIN(black, LEVEL_VIDEO_MAX);
	}
	range = MIN(white - black, 1023);
	white >>= 4;
	black >>= 4;
	base = black * 16;

	handle->wdr.WDR_UpCurve[0] = -16;
	handle->wdr.WDR_UpCurve[65] = 1038;
	for (i = 0; i < CURVE_NUM; i++)
		handle->wdr.WDR_UpCurve[i + 1] = i * 16;
	for (i = black; i < white; i++)
		handle->wdr.WDR_UpCurve[i + 1] = base + (int)(range - pow((float)(range + base - i * 16) / (float)range,
									  handle->wdr.WDR_UpCurve_gama) * range);

	if (handle->wdr.u8DbgLev == WDR_DBG_DRC_API || handle->wdr.u8DbgLev == WDR_DBG_DRC) {
		ISP_DBG("[%s] DLC Curve Up: ", __FUNCTION__);
		for (i = 0; i < CURVE_NUM; i++)
			ISP_DBG("%d,", handle->wdr.WDR_UpCurve[i + 2]);
		ISP_DBG("\n");
	}
}

/* The curve that makes everything darker. */
void DRC_Calc_LoCurve(FEATURE_IQ *handle)
{
	u32 white = handle->wdr.drc_api.u32WhiteLevel;
	u32 black = handle->wdr.drc_api.u32BlackLevel;
	int range;
	u32 base, i;

	if (handle->wdr.YUVRange == 1) {
		white = LEVEL_TO_VIDEO(white);
		black = LEVEL_TO_VIDEO(black);
		white = MIN(white, LEVEL_VIDEO_MAX);
		black = MIN(black, LEVEL_VIDEO_MAX);
	}
	range = MIN(white - black, 1023);
	white >>= 4;
	black >>= 4;
	base = black * 16;

	handle->wdr.WDR_LoCurve[0] = -16;
	handle->wdr.WDR_LoCurve[65] = 1038;
	for (i = 0; i < CURVE_NUM; i++)
		handle->wdr.WDR_LoCurve[i + 1] = i * 16;
	for (i = black; i < white; i++)
		handle->wdr.WDR_LoCurve[i + 1] = base + (int)(pow((float)(i * 16) / (float)(range + base),
								  handle->wdr.WDR_LoCurve_gama) * range);

	if (handle->wdr.u8DbgLev == WDR_DBG_DRC_API || handle->wdr.u8DbgLev == WDR_DBG_DRC) {
		ISP_DBG("[%s] DLC Curve Lo: ", __FUNCTION__);
		for (i = 0; i < CURVE_NUM; i++)
			ISP_DBG("%d,", handle->wdr.WDR_LoCurve[i + 2]);
		ISP_DBG("\n");
	}
}

/* Both curves and the straight line, weighted by "bright enhance" and "asymmetry". */
void DRC_Calc_MixCurve(FEATURE_IQ *handle)
{
	int bright = handle->wdr.drc_api.u32BrigntEnhance;
	int asym = handle->wdr.drc_api.u32Asymmetry;
	int i, mix;

	/* Meant for the ends of WDR_calc. */
	handle->wdr.WDR_LoCurve[0] = -16;
	handle->wdr.WDR_LoCurve[65] = 1038;
	for (i = 0; i < CURVE_NUM; i++) {
		mix = (handle->wdr.WDR_UpCurve[i + 1] * bright + handle->wdr.WDR_LoCurve[i + 1] * (256 - bright)) >> 8;
		handle->wdr.para.WDR_calc[i + 1] = (mix * (256 - asym) + i * 16 * asym) >> 8;
	}
}

static int WDR_Histogram_Comput_3Cut(FEATURE_IQ *handle, u8 enable)
{
	static const s16 wdr_1x_curve_def[CURVE_NUM] = {
		4, 32, 40, 56, 76, 80, 100, 112, 128, 148, 176, 176, 200, 208, 236, 240,
		256, 280, 292, 308, 332, 344, 364, 384, 400, 412, 420, 444, 460, 464, 492, 496,
		520, 528, 544, 568, 580, 608, 616, 624, 644, 664, 684, 692, 704, 724, 748, 760,
		780, 800, 816, 820, 848, 848, 880, 896, 904, 912, 940, 944, 972, 984, 992, 1020,
	};
	static const s16 wdr_fix_curve[CURVE_NUM] = {
		0, 1, 3, 5, 6, 8, 10, 17, 22, 27, 35, 46, 57, 68, 83, 100,
		121, 151, 191, 227, 259, 286, 323, 374, 414, 450, 480, 503, 523, 540, 557, 573,
		591, 609, 626, 643, 659, 675, 689, 703, 717, 731, 746, 761, 777, 792, 806, 819,
		832, 844, 857, 870, 882, 894, 907, 919, 931, 943, 956, 968, 980, 993, 1005, 1017,
	};
	stuWDRIF_WDRPara *para = &handle->wdr.para;
	StuDlc_FinetuneParamaters1 *dlc = &handle->wdr.g_DlcParameters;
	u16 wdr_1x_curve[CURVE_NUM];
	u16 *curve = (u16 *)&para->WDR_calc[1];
	u32 contrast = 0, level0 = 0, level = 0;
	int i;

	if (enable == 0)
		return 0;
	memcpy(wdr_1x_curve, wdr_1x_curve_def, sizeof(wdr_1x_curve));

	if (handle->wdr.defog_api.enable == 1) {
		if (handle->wdr.defog_api.mode == 0) {
			level = handle->wdr.defog_api.auto_level;
			dlc->ucLMaxThreshold = 128;
			dlc->ucLMinThreshold = 34;
			dlc->ucLMaxCorrection = level * 230 / 255;
			dlc->ucLMinCorrection = level * 180 / 255;
			dlc->ucRMaxThreshold = 128;
			dlc->ucRMinThreshold = 34;
			dlc->ucRMaxCorrection = level * 80 / 255;
			dlc->ucRMinCorrection = level * 58 / 255;
			para->WDR_calc[0] = -32;
			para->WDR_calc[65] = 1056;
			if (msDlcHandler_EnhanceContrast(handle, para->out_ucYAvg, para->in_LumaHistogram, para->WDR_calc) != 0)
				return -1;
		} else {
			level = handle->wdr.defog_api.manual_level;
			memcpy(curve, wdr_fix_curve, sizeof(wdr_fix_curve));
			IntpU16(wdr_1x_curve, curve, curve, CURVE_NUM, 1, 255 - level, level, 0);
		}
	}

	if (handle->wdr.drc_api.bEnable == 1) {
		DRC_Calc_MixCurve(handle);
		if (handle->wdr.drc_api.eMode == 0) {
			contrast = DRC_GetHistContrastResult(handle, para);
			level0 = CLAMP(getIntpLevel(120, 50, contrast, 255, 0), 0, 255);
			level = handle->wdr.drc_api.u32AutoLevel * level0 >> 8;
			level = MIN(level, 255);
		} else {
			level = handle->wdr.drc_api.u32ManualLevel;
		}
		IntpU16(wdr_1x_curve, curve, curve, CURVE_NUM, 1, 255 - level, level, 0);
	}

	if (handle->wdr.u8DbgLev == WDR_DBG_DEFOG) {
		ISP_DBG("[%s] = en: %d, mode: %d, auto_level: %d, manual_level: %d, (limit: %d,%d,%d,%d)\n", __FUNCTION__,
			handle->wdr.defog_api.enable, (int)handle->wdr.defog_api.mode, handle->wdr.defog_api.auto_level,
			handle->wdr.defog_api.manual_level, dlc->ucLMaxCorrection, dlc->ucLMinCorrection,
			dlc->ucRMaxCorrection, dlc->ucRMinCorrection);
		ISP_DBG("[%s] DLC Curve: ", __FUNCTION__);
		for (i = 0; i < CURVE_NUM; i++)
			ISP_DBG("%d, ", para->WDR_calc[i]);
		ISP_DBG("\n");
	}
	if (handle->wdr.u8DbgLev == WDR_DBG_DRC) {
		ISP_DBG("[%s] = en: %d, whitelv: %d, blacklv: %d, asym: %d, be: %d, mode: %d, autolv: %d, manulv: %d, (contrast: %d, lv0: %d, lv: %d)\n",
			__FUNCTION__, handle->wdr.drc_api.bEnable, (int)handle->wdr.drc_api.u32WhiteLevel,
			(int)handle->wdr.drc_api.u32BlackLevel, (int)handle->wdr.drc_api.u32Asymmetry,
			(int)handle->wdr.drc_api.u32BrigntEnhance, (int)handle->wdr.drc_api.eMode,
			(int)handle->wdr.drc_api.u32AutoLevel, (int)handle->wdr.drc_api.u32ManualLevel, (int)contrast,
			(int)level0, (int)level);
		ISP_DBG("[%s] DLC Curve: ", __FUNCTION__);
		for (i = 0; i < CURVE_NUM; i++)
			ISP_DBG("%d, ", para->WDR_calc[i]);
		ISP_DBG("\n");
	}
	return 0;
}

void wdr_init(FEATURE_IQ *handle)
{
	handle->wdr.WDR_UpCurve_gama = 3.5;
	handle->wdr.WDR_LoCurve_gama = 6.0;
}

void wdr_if_curve_gen(FEATURE_IQ *handle, stuWDRIF_WDRPara *para)
{
	stuWDRIF_DefogAPI *defog = &handle->wdr.defog_api;
	stuWDRIF_DrcAPI *drc = &handle->wdr.drc_api;
	u32 u4WDRatio;

	handle->wdr.u8DbgLev = property_get_int("iq.debug.feature_lv", 0);
	if (handle->wdr.u8DbgLev == WDR_DBG_DEFOG_API) {
		defog->enable = property_get_int("iq.debug.defog_enable", 0);
		defog->mode = property_get_int("iq.debug.defog_mode", 0);
		defog->auto_level = property_get_int("iq.debug.defog_auto_level", 0);
		defog->manual_level = property_get_int("iq.debug.defog_manual_level", 0);
		handle->wdr.if_defog_setapi(handle, *defog);
	} else if (handle->wdr.u8DbgLev == WDR_DBG_DRC_API) {
		drc->bEnable = property_get_int("iq.debug.drc_bEnable", 0);
		drc->u32WhiteLevel = property_get_int("iq.debug.drc_u32WhiteLevel", 0);
		drc->u32BlackLevel = property_get_int("iq.debug.drc_u32BlackLevel", 0);
		drc->u32Asymmetry = property_get_int("iq.debug.drc_u32Asymmetry", 0);
		drc->u32BrigntEnhance = property_get_int("iq.debug.drc_u32BrigntEnhance", 0);
		drc->eMode = property_get_int("iq.debug.drc_eMode", 0);
		drc->u32ManualLevel = property_get_int("iq.debug.drc_u32ManualLevel", 0);
		drc->u32AutoLevel = property_get_int("iq.debug.drc_u32AutoLevel", 0);
		handle->wdr.if_drc_setapi(handle, *drc);
	}

	if (handle->wdr.bLevelCtrlByAE) {
		u4WDRatio = 0;
		AlgoMgr_GetAE_WDRRatio(&u4WDRatio);
		if (drc->eMode == 1)
			drc->u32ManualLevel = UInterp(1024, 2048, handle->wdr.uLevelMinMax[0], handle->wdr.uLevelMinMax[1],
						      u4WDRatio);
		else
			drc->u32AutoLevel = UInterp(1024, 2048, handle->wdr.uLevelMinMax[0], handle->wdr.uLevelMinMax[1],
						    u4WDRatio);
		ISP_LOG("[%s] u4WDRatio: %d, Interp:%d\n", __FUNCTION__, (int)u4WDRatio, (int)drc->u32ManualLevel);
	}

	memcpy(&handle->wdr.para, para, sizeof(handle->wdr.para));
	handle->wdr.para.out_ucYAvg = msGetAverageLuminous(handle, handle->wdr.para.in_total_pixel_weight_reg,
							   handle->wdr.para.in_total_pixel_count_reg);
	WDR_Histogram_Comput_3Cut(handle, handle->wdr.WDR_enable);
	memcpy(para, &handle->wdr.para, sizeof(handle->wdr.para));
}

/* The curve in use goes to the new one in steps of 3/64. */
void wdr_if_curve_smooth(FEATURE_IQ *handle, stuWDRIF_WDRPara *para)
{
	int i, cur, pre, diff, step;

	handle->wdr.WDR_stable = 1;
	if (handle->wdr.WDR_enable == 0)
		return;
	for (i = 1; i <= CURVE_NUM; i++) {
		cur = handle->wdr.para.WDR_calc[i];
		pre = handle->wdr.para.WDR_Para[i];
		diff = ABS(cur - pre);
		step = cur * 3 >> 6;
		step = MAX(step, 3);
		if (diff > step) {
			cur = cur > pre ? pre + step : pre - step;
			handle->wdr.WDR_stable = 0;
		}
		handle->wdr.para.WDR_Para[i] = cur;
	}
	memcpy(para, &handle->wdr.para, sizeof(handle->wdr.para));
}

static inline void wdr_update_enable(FEATURE_IQ *handle)
{
	handle->wdr.WDR_enable = handle->wdr.defog_api.enable || handle->wdr.drc_api.bEnable;
}

void wdr_if_defog_set_api(FEATURE_IQ *handle, stuWDRIF_DefogAPI api)
{
	memcpy(&handle->wdr.defog_api, &api, sizeof(api));
	wdr_update_enable(handle);
}

void wdr_if_defog_get_api(FEATURE_IQ *handle, stuWDRIF_DefogAPI *api)
{
	memcpy(api, &handle->wdr.defog_api, sizeof(*api));
}

void wdr_if_drc_set_api(FEATURE_IQ *handle, stuWDRIF_DrcAPI api)
{
	memcpy(&handle->wdr.drc_api, &api, sizeof(api));
	wdr_update_enable(handle);
	DRC_Calc_UpCurve(handle);
	DRC_Calc_LoCurve(handle);
}

void wdr_if_drc_get_api(FEATURE_IQ *handle, stuWDRIF_DrcAPI *api)
{
	memcpy(api, &handle->wdr.drc_api, sizeof(*api));
}

void wdr_if_set_yuv_range(FEATURE_IQ *handle, u8 range)
{
	handle->wdr.YUVRange = range;
}

void feature_iq_init(FEATURE_IQ *handle)
{
	handle->wdr.f_init = wdr_init;
	handle->wdr.if_curve_gen = wdr_if_curve_gen;
	handle->wdr.if_curve_smooth = wdr_if_curve_smooth;
	handle->wdr.if_drc_setapi = wdr_if_drc_set_api;
	handle->wdr.if_drc_getapi = wdr_if_drc_get_api;
	handle->wdr.if_defog_setapi = wdr_if_defog_set_api;
	handle->wdr.if_defog_getapi = wdr_if_defog_get_api;
	handle->wdr.if_set_yuv_range = wdr_if_set_yuv_range;
	handle->wdr.YUVRange = 0;

	handle->wdr.defog_api.enable = 0;
	handle->wdr.defog_api.mode = 1;
	handle->wdr.defog_api.auto_level = 255;
	handle->wdr.defog_api.manual_level = 255;

	handle->wdr.drc_api.bEnable = 0;
	handle->wdr.drc_api.eMode = 1;
	handle->wdr.drc_api.u32WhiteLevel = 1023;
	handle->wdr.drc_api.u32BlackLevel = 0;
	handle->wdr.drc_api.u32Asymmetry = 20;
	handle->wdr.drc_api.u32BrigntEnhance = 160;
	handle->wdr.drc_api.u32ManualLevel = 255;
	handle->wdr.drc_api.u32AutoLevel = 255;

	wdr_init(handle);
	DRC_Calc_UpCurve(handle);
	DRC_Calc_LoCurve(handle);
}
