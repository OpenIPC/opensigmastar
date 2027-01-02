#include <math.h>
#include <string.h>
#include <android/log.h>
#include "drv_cam_autoexposure.h"

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define DIV_ROUND(a, b) (((a) + ((b) >> 1)) / MAX(b, 1))

#define DBG_WDR 0x4
#define WDR_LOG(handle, ...) do { \
	if ((handle)->uDbgLevel & DBG_WDR) \
		__android_log_print(ANDROID_LOG_VERBOSE, "AE", __VA_ARGS__); \
} while (0)

int pAE_CalHistogram(cam_ae_handle_t *handle, AE_HIST_SPEC *pSpec);
u32 pAE_CalSortYByPcent(cam_ae_handle_t *handle, int nth, bool bFromBright, u32 u4Pcentx10);
int pAE_GetSceneDynamicRange(cam_ae_handle_t *handle);
int pAE_GetWDRDarkToneHistStd(cam_ae_handle_t *handle, u32 *pHist, AE_HIST_WDR_DT_STS *pSts);

/* Without a jump of more than u4EVx100 *pRet and the result stay undefined. */
int pAE_CalPcentOfEVX(u32 *pBins, u32 u4BinLen, bool bFromBright, u32 u4EVx100, u32 *pRet)
{
	u32 u4Sum = 0;
	u32 u4Wght = 0;
	u32 u4UnitP = ((u4BinLen >> 1) + 100) / u4BinLen;
	s32 idx;

	if (bFromBright == TRUE) {
		for (idx = u4BinLen - 1; idx >= 0; idx--) {
			u4Wght += u4UnitP;
			u4Sum += pBins[idx] * u4UnitP;
			if (idx - 1 >= 0 &&
			    (u32)(fabs(log2(u4Sum / u4Wght) - log2(pBins[idx - 1])) * 100) > u4EVx100) {
				*pRet = u4Wght;
				break;
			}
		}
	} else {
		for (idx = 0; idx < (s32)u4BinLen; idx++) {
			u4Wght += u4UnitP;
			u4Sum += pBins[idx] * u4UnitP;
			if (idx + 1 < (s32)u4BinLen &&
			    (u32)(fabs(log2(u4Sum / u4Wght) - log2(pBins[idx + 1])) * 100) > u4EVx100) {
				*pRet = u4Wght;
				break;
			}
		}
	}
	return 0;
}

int pAE_FindWDRDarkTonePeak(cam_ae_handle_t *handle, AE_HIST_WDR_DT_STS *pSts)
{
	u32 *pHist = handle->strAEStat.u4Hist[1];
	u32 pLPFHist[128] = { 0 };
	const u32 u4LPF[5] = { 1, 2, 4, 2, 1 };
	u32 u4Cnt = handle->u4AvgY >> 1;
	u32 u4TotalPixelCnt = 0;
	u32 u4HistCnt = 0;
	u32 u4HistSum = 0;
	u32 i, j;

	for (i = 0; i < u4Cnt; i++) {
		if (i >= 2) {
			u32 u4Sum = 0;

			for (j = 0; j < 5; j++)
				u4Sum += pHist[i + j] * u4LPF[j];
			pLPFHist[i] = (u4Sum + 5) / 10;
		} else {
			pLPFHist[i] = pHist[i];
		}
	}
	pAE_GetWDRDarkToneHistStd(handle, pLPFHist, pSts);
	for (i = 0; i < u4Cnt; i++) {
		u4TotalPixelCnt += pHist[i];
		if (pLPFHist[i] >= pSts->u4Mean + (pSts->u4Std >> 1))
			pSts->u4PeakY = i * 2;
	}
	i = 0;
	do {
		u4HistCnt += pHist[i];
		u4HistSum += pHist[i] * (i * 2);
		i++;
	} while (i <= pSts->u4PeakY >> 1);

	pSts->u4AvgYUnderPeakx10 = (u4HistSum * 10 + (u4HistCnt >> 1)) / MAX(u4HistCnt, 1);
	pSts->u4PcentUnderPeck = (u4HistCnt * 1000 + (u4TotalPixelCnt >> 1)) / u4TotalPixelCnt;
	return 0;
}

int pAE_GetWDRDarkToneHistStd(cam_ae_handle_t *handle, u32 *pHist, AE_HIST_WDR_DT_STS *pSts)
{
	u32 u4Cnt = handle->u4AvgY >> 1;
	u32 u4Mean = 0;
	double fStd = 0;
	int i;

	if (u4Cnt) {
		for (i = 0; i < u4Cnt; i++)
			u4Mean += pHist[i];
		u4Mean /= u4Cnt;
		for (i = 0; i < u4Cnt; i++)
			fStd += (double)pHist[i] * (double)pHist[i];
	}
	fStd = pow(fStd / (s32)u4Cnt - u4Mean * u4Mean, 0.5);
	pSts->u4Mean = u4Mean;
	pSts->u4Std = (u32)fStd;
	return 0;
}

int pAE_GetWDRDarkToneTarget(cam_ae_handle_t *handle)
{
	u32 *pHist = handle->strAEStat.u4Hist[1];
	AE_HIST_SPEC strHistSpec = { 0 };
	AE_HIST_SPEC strHistSpec2 = { 0 };
	AE_HIST_SPEC strHistSpec3 = { 0 };
	INTP_LUT strWDRDTTarget = handle->strWDR.strWDRDTTarget;
	u32 u4StsGain, u4MTPcent, u4MTTarget;

	strHistSpec.eHistOp = AE_HIST_OP_ACC_THD;
	strHistSpec.eStartPoint = AE_TONE_DARK;
	strHistSpec.u4TotalThd = handle->u4CurY;
	strHistSpec.u4OutputBins = 256;
	strHistSpec.u4InputBins = 128;
	strHistSpec.pHist = pHist;
	pAE_CalHistogram(handle, &strHistSpec);
	handle->strWDR.u4StsWDRDarkHalfAvgYx4 = strHistSpec.u4AvgYx4;
	handle->strWDR.u4StsWDRDarkHalfAvgYx4Smooth = handle->strWDR.u4StsWDRDarkHalfAvgYx4Smooth ?
		(handle->strWDR.u4StsWDRDarkHalfAvgYx4Smooth * 3 + handle->strWDR.u4StsWDRDarkHalfAvgYx4) >> 2 : handle->strWDR.u4StsWDRDarkHalfAvgYx4;

	handle->strWDR.u4StsWDRDarkHalfPcentD2 = strHistSpec.u4AccPcentx10 >> 1;
	strHistSpec2.eHistOp = AE_HIST_OP_ACC_PCENT;
	strHistSpec2.eStartPoint = AE_TONE_DARK;
	strHistSpec2.bSkip = FALSE;
	strHistSpec2.u4TotalPcentx10 = handle->strWDR.u4StsWDRDarkHalfPcentD2;
	strHistSpec2.u4OutputBins = 256;
	strHistSpec2.u4InputBins = 128;
	strHistSpec2.pHist = pHist;
	handle->strWDR.u4StsWDRDarkBlockY = pAE_CalSortYByPcent(handle, 0, FALSE, strHistSpec.u4AccPcentx10);
	pAE_CalHistogram(handle, &strHistSpec2);
	handle->strWDR.u4StsWDRDarkHalfPcentD2AvgY = strHistSpec2.u4AvgY;
	handle->strWDR.u4StsWDRDarkHalfPcentD2AvgYx4Smooth = handle->strWDR.u4StsWDRDarkHalfPcentD2AvgYx4Smooth ?
		(handle->strWDR.u4StsWDRDarkHalfPcentD2AvgYx4Smooth * 3 + strHistSpec2.u4AvgYx4 + 2) >> 2 : strHistSpec2.u4AvgYx4;
	handle->strWDR.u4StsWDRDarkHalfPcentD2AvgYx4Smooth = handle->strWDR.u4StsWDRDarkHalfPcentD2AvgYx4Smooth > 1020 ? 1020 :
		handle->strWDR.u4StsWDRDarkHalfPcentD2AvgYx4Smooth == 0 ? 1 : handle->strWDR.u4StsWDRDarkHalfPcentD2AvgYx4Smooth;

	handle->strWDR.u4StsWDRDominateCenterQuarterEV = (handle->u4CurY * 4 * 16384 + (handle->strWDR.u4StsWDRDarkHalfAvgYx4Smooth >> 1)) /
		MAX(handle->strWDR.u4StsWDRDarkHalfAvgYx4Smooth, 1);
	handle->strWDR.u4StsWDRDarkHalfPcentD2AvgYTarget = UNInterp(strWDRDTTarget, handle->strWDR.u4StsWDRDominateCenterQuarterEV);
	u4StsGain = (handle->strWDR.u4StsWDRDarkHalfPcentD2AvgYTarget * 4096 + (handle->strWDR.u4StsWDRDarkHalfPcentD2AvgYx4Smooth >> 1)) /
		MAX(handle->strWDR.u4StsWDRDarkHalfPcentD2AvgYx4Smooth, 1);
	handle->strWDR.bDTHit = u4StsGain >= 1024 ? TRUE : FALSE;

	u4MTPcent = UNInterp(handle->strWDR.strWDRMTPcent, handle->i4CurBV);
	u4MTTarget = UNInterp(handle->strWDR.strWDRMTTarget, handle->i4CurBV);
	strHistSpec3.eHistOp = AE_HIST_OP_ACC_PCENT;
	strHistSpec3.eStartPoint = AE_TONE_BRIGHT;
	strHistSpec3.bSkip = (1024 - u4MTPcent) >> 1;
	strHistSpec3.u4TotalPcentx10 = u4MTPcent;
	strHistSpec3.u4OutputBins = 256;
	strHistSpec3.u4InputBins = 128;
	strHistSpec3.pHist = pHist;
	pAE_CalHistogram(handle, &strHistSpec3);
	handle->strWDR.u4MTStsTarget = (handle->u4CurY * u4MTTarget + (strHistSpec3.u4AvgY >> 1)) / strHistSpec3.u4AvgY;
	handle->strWDR.u4DTStsTarget = (handle->u4CurY * u4StsGain + 512) >> 10;

	handle->strWDR.u4StsDTMax = MIN(255, handle->strWDR.u4StsDefTarget + UNInterp(handle->strWDR.strWDRDTUpper, handle->i4CurBV));
	handle->strWDR.u4StsDTMin = MAX(0, (int)(handle->strWDR.u4StsDefTarget - UNInterp(handle->strWDR.strWDRDTLower, handle->i4CurBV)));
	handle->strWDR.u4StsWDRDTFinalTarget = MAX(handle->strWDR.u4DTStsTarget, handle->strWDR.u4MTStsTarget);
	handle->strWDR.u4StsWDRDTFinalTarget = MIN(MAX(handle->strWDR.u4StsWDRDTFinalTarget, handle->strWDR.u4StsDTMin), handle->strWDR.u4StsDTMax);
	return 0;
}

int pAE_GetWDRBrightToneTarget(cam_ae_handle_t *handle)
{
	AE_HIST_SPEC strHistSpec = { 0 };
	u32 u4BrightWghtY;
	u32 u4BrightY;

	handle->strWDR.u4StsDefTarget = UNInterp(handle->strWDR.strWDRTarget, handle->i4CurBV);
	handle->strWDR.u4StsBTMax = MIN(255, handle->strWDR.u4StsDefTarget + UNInterp(handle->strWDR.strWDRBTUpper, handle->i4CurBV));
	handle->strWDR.u4StsBTMin = MAX(0, (int)(handle->strWDR.u4StsDefTarget - UNInterp(handle->strWDR.strWDRBTLower, handle->i4CurBV)));

	handle->strWDR.u4StsWDRBTSkipP = UNInterp(handle->strWDR.strWDRBTSkipPcent, handle->i4CurBV);
	strHistSpec.eHistOp = handle->strWDR.strWDRBrightTone.eHistOp;
	strHistSpec.eStartPoint = handle->strWDR.strWDRBrightTone.eStartPoint;
	strHistSpec.bSkip = TRUE;
	strHistSpec.u4SkipPcentx10 = handle->strWDR.u4StsWDRBTSkipP;
	strHistSpec.u4OutputBins = 256;
	strHistSpec.u4InputBins = 128;
	strHistSpec.pHist = handle->strAEStat.u4Hist[1];
	handle->strWDR.strWDRBrightTone.u4StsPcent = UNInterp(handle->strWDR.strWDRBrightTone.strTotalPcentByLUT, handle->i4CurBV);
	strHistSpec.u4TotalPcentx10 = handle->strWDR.strWDRBrightTone.u4StsPcent;
	pAE_CalHistogram(handle, &strHistSpec);
	handle->strWDR.strWDRBrightTone.u4StsTarget = UNInterp(handle->strWDR.strWDRBrightTone.strTargetByLUT, handle->strSceneDR.u4DR);

	handle->strWDR.u4StsRefBlkYPcent = UNInterp(handle->strWDR.strWDRRefBlkYPcentLUT, handle->i4CurBV);
	handle->strWDR.u4StsRefBlkYWght = UNInterp(handle->strWDR.strWDRRefBlkYWghtLUT, handle->i4CurBV);
	handle->strWDR.u4StsRefBlkYValue = pAE_CalSortYByPcent(handle, 0, TRUE, handle->strWDR.u4StsRefBlkYPcent);
	handle->strWDR.strWDRBrightTone.u4CurY = strHistSpec.u4AvgY;
	u4BrightWghtY = (handle->strWDR.u4StsRefBlkYValue * handle->strWDR.u4StsRefBlkYWght +
			 handle->strWDR.strWDRBrightTone.u4CurY * (1024 - handle->strWDR.u4StsRefBlkYWght) + 512) >> 10;
	handle->strWDR.u4StsWghtYValue = MAX(u4BrightWghtY, 1);
	handle->strWDR.u4StsWDRBTTarget = (handle->u4CurY * handle->strWDR.strWDRBrightTone.u4StsTarget + (handle->strWDR.u4StsWghtYValue >> 1)) /
		handle->strWDR.u4StsWghtYValue;
	u4BrightY = pAE_CalSortYByPcent(handle, 0, TRUE, handle->strWDR.strWDRBrightTone.u4StsPcent);
	handle->strWDR.u4StsWDRBTBlkY = u4BrightY;
	handle->strWDR.u4StsBlkTargetUpper = (handle->u4CurY * handle->strWDR.strWDRBrightTone.u4StsTarget + (u4BrightY >> 1)) /
		MAX(u4BrightY, 1);
	handle->strWDR.u4StsWDRBTFinalTarget = MIN(MAX(handle->strWDR.u4StsWDRBTTarget, handle->strWDR.u4StsBTMin), handle->strWDR.u4StsBTMax);
	return 0;
}

int pAE_GetWDRSceneTarget(cam_ae_handle_t *handle)
{
	u32 u4WDRTarget = 0;
	double fEvDiff;

	if (handle->strWDR.bEnable == FALSE)
		return handle->u4Target;

	pAE_GetSceneDynamicRange(handle);
	pAE_GetWDRBrightToneTarget(handle);
	pAE_GetWDRDarkToneTarget(handle);

	if (handle->strWDR.bDTHit == TRUE) {
		u32 u4MaxDTTarget;

		switch (handle->strWDR.eBlendOpt) {
		case eWDR_BLND_BRIGHTAREA: {
			u32 u4Max = MAX(handle->strWDR.u4StsWDRBTBlkY, handle->strWDR.strWDRBrightTone.u4CurY);
			u32 u4Min = MIN(handle->strWDR.u4StsWDRBTBlkY, handle->strWDR.strWDRBrightTone.u4CurY);

			u4MaxDTTarget = (handle->strWDR.u4StsWDRBTFinalTarget * handle->strWDR.u4MaxDTRatio + 512) >> 10;
			handle->strWDR.u4StsBoundedDTTarget = MIN(u4MaxDTTarget, handle->strWDR.u4StsWDRDTFinalTarget);
			handle->strWDR.u4StsFlatRatio = UNInterp(handle->strWDR.strWDRTargetByFlatRatio, u4Max * 1024 / MAX(u4Min, 1));
			u4WDRTarget = UInterp(0, 1024, handle->strWDR.u4StsBoundedDTTarget, handle->strWDR.u4StsWDRBTFinalTarget, handle->strWDR.u4StsFlatRatio);
			break;
		}
		case eWDR_BLND_FIXRATIO:
			u4MaxDTTarget = (handle->strWDR.u4StsWDRBTFinalTarget * handle->strWDR.u4MaxDTRatio + 512) >> 10;
			handle->strWDR.u4StsBoundedDTTarget = MIN(u4MaxDTTarget, handle->strWDR.u4StsWDRDTFinalTarget);
			handle->strWDR.u4StsFixRatio = UNInterp(handle->strWDR.strWDRTargetByFixRatio, handle->i4CurBV);
			u4WDRTarget = UInterp(0, 1024, handle->strWDR.u4StsBoundedDTTarget, handle->strWDR.u4StsWDRBTFinalTarget, handle->strWDR.u4StsFixRatio);
			break;
		}
	} else {
		u32 u4MaxDTTarget = (handle->strWDR.u4StsWDRBTFinalTarget * handle->strWDR.u4MaxDTRatio + 512) >> 10;

		handle->strWDR.u4StsBoundedDTTarget = MIN(u4MaxDTTarget, handle->strWDR.u4StsWDRDTFinalTarget);
		u4WDRTarget = handle->strWDR.u4StsWDRBTFinalTarget;
	}

	fEvDiff = log2((double)u4WDRTarget / (double)MAX(handle->u4CurY, 1));
	WDR_LOG(handle, "=============================s=======================================\n");
	WDR_LOG(handle, "CurY/SceneTarget, %d,%d, BT/BT_Upper/Bounded/FlatRatio/DT, %d, %d, %d, %d, %d\n"
		"BT Target/Min/Max, %d,%d,%d, BV(LV)/EVDiff, %d,%d,%g,%g, DR, %d,(P:%d),%d,(P:%d),%d,%d \n",
		handle->u4CurY, u4WDRTarget, handle->strWDR.u4StsWDRBTFinalTarget, handle->strWDR.u4StsBlkTargetUpper,
		handle->strWDR.u4StsBoundedDTTarget, handle->strWDR.u4StsFlatRatio, handle->strWDR.u4StsWDRDTFinalTarget,
		handle->strWDR.u4StsWDRBTTarget, handle->strWDR.u4StsBTMin, handle->strWDR.u4StsBTMax, (int)handle->i4CurBV, handle->u4CurLVx10,
		fEvDiff, fabs(fEvDiff), handle->strSceneDR.u4StsBTY, handle->strSceneDR.u4StsBrightPcent,
		handle->strSceneDR.u4StsDTY, handle->strSceneDR.u4StsDarkPcent, handle->strSceneDR.u4DR,
		(u32)((double)handle->strSceneDR.u4DR / 16384 * 1000));
	WDR_LOG(handle, "WDR_BT, WDR Target/Y/Pcent/Skip, %d,%d,%d,%d, Blk Y/Pcent,%d,%d, BlkWght,%d, BT_BLK_Upper, %d\n",
		handle->strWDR.strWDRBrightTone.u4StsTarget, handle->strWDR.strWDRBrightTone.u4CurY, handle->strWDR.strWDRBrightTone.u4StsPcent,
		handle->strWDR.u4StsWDRBTSkipP, handle->strWDR.u4StsRefBlkYValue, handle->strWDR.u4StsRefBlkYPcent, handle->strWDR.u4StsRefBlkYWght,
		handle->strWDR.u4StsBlkTargetUpper);
	WDR_LOG(handle, "WDR_DT,MT/DT Target,%d,%d,DT Min/Max,%d,%d, EV/Tgt/HalfY/HalfPD2/HalfPD2AvgY/BlkY,%d,%d,%d,%d,%d,%d, ",
		handle->strWDR.u4MTStsTarget, handle->strWDR.u4DTStsTarget, handle->strWDR.u4StsDTMin, handle->strWDR.u4StsDTMax,
		handle->strWDR.u4StsWDRDominateCenterQuarterEV, handle->strWDR.u4StsWDRDarkHalfPcentD2AvgYTarget,
		handle->strWDR.u4StsWDRDarkHalfAvgYx4 >> 2, handle->strWDR.u4StsWDRDarkHalfPcentD2, handle->strWDR.u4StsWDRDarkHalfPcentD2AvgY,
		handle->strWDR.u4StsWDRDarkBlockY);
	WDR_LOG(handle, "=============================e=======================================\n");
	return u4WDRTarget;
}
