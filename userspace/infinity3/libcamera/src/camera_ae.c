#include "camera_priv.h"

#define AE_OK() HANDLE_OK(strCameraInfo.pAeHandle, "AE")
#define AE_CALL(func, ...) strCameraInfo.pAeHandle->pAE_##func(strCameraInfo.pAeHandle, ##__VA_ARGS__)

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

MS_CAM_S32 MS_CAM_SetFlicker(MS_FLICKER_TYPE eFlicker)
{
	if (!AE_OK())
		return -1;
	if (eFlicker == MS_FLICKER_TYPE_DISABLE)
		return AE_CALL(SetFlickerMode, AE_FLICKER_DISABLE);
	AE_CALL(SetFlickerMode, AE_FLICKER_MANUAL);
	return AE_CALL(SetFlicker, eFlicker == MS_FLICKER_TYPE_50HZ ? BANDING_50HZ : BANDING_60HZ);
}

MS_CAM_S32 MS_CAM_GetFlicker(MS_FLICKER_TYPE *eFlicker)
{
	AE_FLICKER_MODE ae_flicker_mode = AE_FLICKER_MANUAL;
	AE_BANDING ae_flicker = BANDING_60HZ;

	if (!AE_OK())
		return -1;
	AE_CALL(GetFlickerMode, &ae_flicker_mode);
	if (ae_flicker_mode == AE_FLICKER_DISABLE) {
		*eFlicker = MS_FLICKER_TYPE_DISABLE;
		return 0;
	}
	AE_CALL(GetFlicker, &ae_flicker);
	switch (ae_flicker) {
	case BANDING_60HZ:
		*eFlicker = MS_FLICKER_TYPE_60HZ;
		return 0;
	case BANDING_50HZ:
		*eFlicker = MS_FLICKER_TYPE_50HZ;
		return 0;
	default:
		return -1;
	}
}

MS_CAM_S32 MS_CAM_SetSMState(MS_CAM_ISP_SM_STATE eState)
{
	if (!AE_OK())
		return -1;
	if (eState == MS_ISP_STATE_PAUSE)
		AE_CALL(Pause);
	else
		AE_CALL(Resume);
	return 0;
}

MS_CAM_S32 MS_CAM_SetTarget(MS_CAM_AE_TARGETTYPE *AeTarget)
{
	if (!AE_OK())
		return -1;
	return AE_CALL(SetTarget, (INTP_LUT *)&AeTarget->strTarget);
}

MS_CAM_S32 MS_CAM_SetConvergeThd(MS_CONVTHDTYPE *ConvThd)
{
	if (!AE_OK())
		return -1;
	return AE_CALL(SetConvergeThd, ConvThd->nInThd, ConvThd->nOutThd);
}

MS_CAM_S32 MS_CAM_GetConvergeThd(MS_CONVTHDTYPE *eConvThd)
{
	if (!AE_OK())
		return -1;
	return AE_CALL(GetConvergeThd, &eConvThd->nInThd, &eConvThd->nOutThd);
}

MS_CAM_S32 MS_CAM_SetConvergeSpeed(MS_CONVSPEEDTYPE *eConvSpeed)
{
	if (!AE_OK())
		return -1;
	return AE_CALL(SetConvergeSpeed, eConvSpeed->nSpeedX, eConvSpeed->nSpeedY);
}

MS_CAM_S32 MS_CAM_GetConvergeSpeed(MS_CONVSPEEDTYPE *eConvSpeed)
{
	if (!AE_OK())
		return -1;
	return AE_CALL(GetConvergeSpeed, eConvSpeed->nSpeedX, eConvSpeed->nSpeedY);
}

MS_CAM_S32 MS_CAM_SetAEWinWgtType(MS_CAM_AE_WIN_WGT_TYPE *eSetAeWinWgtType)
{
	if (!AE_OK())
		return -1;
	return AE_CALL(SetAEWinWgtType, (AE_WIN_WGT)*eSetAeWinWgtType);
}

MS_CAM_S32 MS_CAM_GetAEWinWgtType(MS_CAM_AE_WIN_WGT_TYPE *eSetAeWinWgtType)
{
	if (!AE_OK())
		return -1;
	return AE_CALL(GetAEWinWgtType, (AE_WIN_WGT *)eSetAeWinWgtType);
}

static inline void lut_to_ae(INTP_LUT *d, const MS_INTP_LUT *s)
{
	int i;

	d->u2NumOfPoints = s->u2NumOfPoints;
	for (i = 0; i < 8; i++) {
		d->i4X[i] = s->i4X[i];
		d->i4Y[i] = s->i4Y[i];
	}
}

static inline void lut_from_ae(MS_INTP_LUT *d, const INTP_LUT *s)
{
	int i;

	d->u2NumOfPoints = s->u2NumOfPoints;
	for (i = 0; i < 8; i++) {
		d->i4X[i] = s->i4X[i];
		d->i4Y[i] = s->i4Y[i];
	}
}

MS_CAM_S32 MS_CAM_SetAEStrategy(MS_AE_STRATEGY_S *eSetAeStrategy)
{
	AE_STRATEGY_PARAM strParam;

	if (!AE_OK())
		return -1;
	strParam.eStrategy = (AE_STRATEGY)eSetAeStrategy->eAEStrategyMode;
	strParam.u4Weighting = eSetAeStrategy->u4Weighting;
	lut_to_ae(&strParam.strLowerBound, &eSetAeStrategy->u4LowerOffset);
	lut_to_ae(&strParam.strUpperBound, &eSetAeStrategy->u4UpperOffset);
	return AE_CALL(SetAEStrategy, strParam);
}

MS_CAM_S32 MS_CAM_GetAEStrategy(MS_AE_STRATEGY_S *eSetAeStrategy)
{
	AE_STRATEGY_PARAM strParam;

	if (!AE_OK())
		return -1;
	AE_CALL(GetAEStrategy, &strParam);
	eSetAeStrategy->eAEStrategyMode = (MS_AE_STRATEGY_E)strParam.eStrategy;
	eSetAeStrategy->u4Weighting = strParam.u4Weighting;
	lut_from_ae(&eSetAeStrategy->u4LowerOffset, &strParam.strLowerBound);
	lut_from_ae(&eSetAeStrategy->u4UpperOffset, &strParam.strUpperBound);
	return 0;
}

MS_CAM_S32 MS_CAM_SetAEWinWgt(MS_CAM_AE_WINWGT *eSetAeWinWgt)
{
	AE_WIN_WGT id;

	if (!AE_OK())
		return -1;
	switch (eSetAeWinWgt->eID) {
	case MS_AE_AVERAGE:
		id = AE_AVERAGE;
		break;
	case MS_AE_CENTER_WGHT:
		id = AE_CENTER_WGHT;
		break;
	default:
		id = AE_SPOT;
		break;
	}
	AE_CALL(SetAEWinWgtType, id);
	return AE_CALL(SetAEWinWgt, id, eSetAeWinWgt->nWghtTbl);
}

MS_CAM_S32 MS_CAM_GetAEWinWgt(MS_CAM_AE_WINWGT *eSetAeWinWgt)
{
	if (!AE_OK())
		return -1;
	AE_CALL(GetAEWinWgtType, (AE_WIN_WGT *)&eSetAeWinWgt->eID);
	return AE_CALL(GetAEWinWgt, eSetAeWinWgt->eID, eSetAeWinWgt->nWghtTbl);
}

MS_CAM_S32 MS_CAM_SetPlainExpTbl(MS_AE_EXPO_TBLTYPE *ePExpTbl)
{
	AE_EXPO_TBL strTBL;

	if (!AE_OK())
		return -1;
	memcpy(strTBL.ExpoTbl, ePExpTbl->ExpoTbl, sizeof(ePExpTbl->ExpoTbl));
	strTBL.u4NumPoints = ePExpTbl->u4NumPoints;
	return AE_CALL(SetPlainExpTbl, &strTBL);
}

MS_CAM_S32 MS_CAM_GetPlainExpTbl(MS_AE_EXPO_TBLTYPE *ePExpTbl)
{
	AE_EXPO_TBL strTBL;

	if (!AE_OK())
		return -1;
	AE_CALL(GetPlainExpTbl, &strTBL);
	memcpy(ePExpTbl->ExpoTbl, strTBL.ExpoTbl, sizeof(ePExpTbl->ExpoTbl));
	ePExpTbl->u4NumPoints = strTBL.u4NumPoints;
	return 0;
}

MS_CAM_S32 MS_CAM_SetMinMaxShutterUS(MS_MIN_MAX_SHUTTERTYPE *nSetMinMaxShutter)
{
	u32 max;

	if (!AE_OK())
		return -1;
	max = strCameraInfo.pAeHandle->strExpoVal.u4HWSensorMaxUS;
	nSetMinMaxShutter->u4MinShutterUS = MIN(MAX(nSetMinMaxShutter->u4MinShutterUS, 1), max);
	nSetMinMaxShutter->u4MaxShutterUS = MIN(MAX(nSetMinMaxShutter->u4MaxShutterUS, 1), max);
	return AE_CALL(SetMinMaxShutterUS, nSetMinMaxShutter->u4MinShutterUS, nSetMinMaxShutter->u4MaxShutterUS);
}

MS_CAM_S32 MS_CAM_GetMinMaxShutterUS(MS_MIN_MAX_SHUTTERTYPE *nSetMinMaxShutter)
{
	if (!AE_OK())
		return -1;
	return AE_CALL(GetMinMaxShutterUS, &nSetMinMaxShutter->u4MinShutterUS, &nSetMinMaxShutter->u4MaxShutterUS);
}

MS_CAM_S32 MS_CAM_SetMinMaxAperture(MS_MIN_MAX_APERTURETYPE *nSetMinMaxAperture)
{
	if (!AE_OK())
		return -1;
	nSetMinMaxAperture->u4MinFNx10 = MAX(MIN(nSetMinMaxAperture->u4MinFNx10, 220), 10);
	nSetMinMaxAperture->u4MaxFNx10 = MAX(MIN(nSetMinMaxAperture->u4MaxFNx10, 220), 10);
	return AE_CALL(SetMinMaxAperture, nSetMinMaxAperture->u4MinFNx10, nSetMinMaxAperture->u4MaxFNx10);
}

MS_CAM_S32 MS_CAM_GetMinMaxAperture(MS_MIN_MAX_APERTURETYPE *nSetMinMaxAperture)
{
	if (!AE_OK())
		return -1;
	return AE_CALL(GetMinMaxAperture, &nSetMinMaxAperture->u4MinFNx10, &nSetMinMaxAperture->u4MaxFNx10);
}

MS_CAM_S32 MS_CAM_SetMinGains(MS_CAM_MIN_GAINTYPE *nSetMinGains)
{
	if (!AE_OK())
		return -1;
	nSetMinGains->u4MinISPGain = MAX(nSetMinGains->u4MinISPGain, 1024);
	nSetMinGains->u4MinSensorGain = MAX(nSetMinGains->u4MinSensorGain, 1024);
	return AE_CALL(SetMinGains, nSetMinGains->u4MinISPGain, nSetMinGains->u4MinSensorGain);
}

MS_CAM_S32 MS_CAM_GetMinGains(MS_CAM_MIN_GAINTYPE *nSetMinGains)
{
	if (!AE_OK())
		return -1;
	return AE_CALL(GetMinGains, &nSetMinGains->u4MinISPGain, &nSetMinGains->u4MinSensorGain);
}

MS_CAM_S32 MS_CAM_SetMaxGains(MS_CAM_MAX_GAINTYPE *nSetMaxGains)
{
	if (!AE_OK())
		return -1;
	nSetMaxGains->u4MaxISPGain = MAX(nSetMaxGains->u4MaxISPGain, 1024);
	nSetMaxGains->u4MaxSensorGain = MAX(nSetMaxGains->u4MaxSensorGain, 1024);
	return AE_CALL(SetMaxGains, nSetMaxGains->u4MaxISPGain, nSetMaxGains->u4MaxSensorGain);
}

MS_CAM_S32 MS_CAM_GetMaxGains(MS_CAM_MAX_GAINTYPE *nSetMaxGains)
{
	if (!AE_OK())
		return -1;
	return AE_CALL(GetMaxGains, &nSetMaxGains->u4MaxISPGain, &nSetMaxGains->u4MaxSensorGain);
}

MS_CAM_S32 MS_CAM_GetAEHistWghtY(MS_CAM_AE_HIST_WGHT_Y *eAeHistWghtY)
{
	if (!AE_OK())
		return -1;
	eAeHistWghtY->nLumY = AE_CALL(GetLumY);
	eAeHistWghtY->nAvgY = AE_CALL(GetAvgY);
	AE_CALL(GetHist, eAeHistWghtY->nHits);
	return 0;
}

MS_CAM_S32 MS_CAM_SetAEMode(MS_CAM_ISP_OP_MODE *eAeMode)
{
	if (!AE_OK())
		return -1;
	return AE_CALL(SetExpMode, *eAeMode == MS_ISP_MANUAL_MODE ? AE_MODE_M : AE_MODE_A);
}

MS_CAM_S32 MS_CAM_GetAEMode(MS_CAM_ISP_OP_MODE *eAeMode)
{
	AE_EXP_MODE eMode;

	if (!AE_OK())
		return -1;
	AE_CALL(GetExpMode, &eMode);
	switch (eMode) {
	case AE_MODE_A:
		*eAeMode = MS_ISP_AUTO_MODE;
		break;
	case AE_MODE_AV:
	case AE_MODE_SV:
	case AE_MODE_TV:
	case AE_MODE_M:
		*eAeMode = MS_ISP_MANUAL_MODE;
		break;
	default:
		return -1;
	}
	return 0;
}

MS_CAM_S32 MS_CAM_GetAEWDR(bool *bEnable)
{
	if (!AE_OK())
		return -1;
	return AE_CALL(GetWDREnable, bEnable);
}

MS_CAM_S32 MS_CAM_SetAEWDR(bool bEnable)
{
	if (!AE_OK())
		return -1;
	return AE_CALL(SetWDREnable, bEnable);
}

MS_CAM_S32 MS_CAM_GetCurExpoWGain(MS_CAM_GET_CUR_EXP_GAINTYPE *eGetCurExpGain)
{
	if (!AE_OK())
		return -1;
	return AE_CALL(GetCurExpoWGain, eGetCurExpGain->u4FNx10, eGetCurExpGain->u4SensorGain,
		       eGetCurExpGain->u4ISPGain, eGetCurExpGain->u4US);
}

MS_CAM_S32 MS_CAM_GetManualExpoWGain(MS_CAM_SET_EXP_GAINTYPE *eSetExpGain)
{
	if (!AE_OK())
		return -1;
	return AE_CALL(GetManualExpoWGain, &eSetExpGain->u4FNx10, &eSetExpGain->u4SensorGain,
		       &eSetExpGain->u4ISPGain, &eSetExpGain->u4US);
}

MS_CAM_S32 MS_CAM_SetManualExpoWGain(MS_CAM_SET_EXP_GAINTYPE *eSetExpGain)
{
	if (!AE_OK())
		return -1;
	return AE_CALL(SetManualExpoWGain, eSetExpGain->u4FNx10, eSetExpGain->u4SensorGain,
		       eSetExpGain->u4ISPGain, eSetExpGain->u4US);
}

MS_CAM_S32 MS_CAM_SetAETarget(MS_CAM_AE_TARGETTYPE *eAETarget)
{
	if (!AE_OK())
		return -1;
	AE_CALL(SetTarget, (INTP_LUT *)&eAETarget->strTarget);
	AE_CALL(SetEVGrad, eAETarget->nGrad);
	AE_CALL(SetEVComp, eAETarget->nComp);
	return 0;
}

MS_CAM_S32 MS_CAM_GetAETarget(MS_CAM_AE_TARGETTYPE *eAETarget)
{
	if (!AE_OK())
		return -1;
	AE_CALL(GetTarget, (INTP_LUT *)&eAETarget->strTarget);
	AE_CALL(GetEVGrad, &eAETarget->nGrad);
	AE_CALL(GetEVComp, (s32 *)&eAETarget->nComp);
	return 0;
}

MS_CAM_S32 MS_CAM_GetExposureValue(MS_CAM_EXPOSUREVALUETYPE *ExposureValue)
{
	if (!AE_OK())
		return -1;
	AE_CALL(GetManualExpo, &ExposureValue->nApertureFNumber, &ExposureValue->nSensitivity,
		&ExposureValue->nShutterSpeedUsec);
	return 0;
}

MS_CAM_S32 MS_CAM_ISP_Regist_ApertureCallBack(MS_CAM_APERTURE_CB func, void *data)
{
	if (!AE_OK())
		return -1;
	strCameraInfo.pAeHandle->pAE_CustomerApertureCBFunc = func;
	strCameraInfo.pAeHandle->pAE_CustomerApertureCBData = data;
	return 0;
}

/* Only what differs from the current state is written. */
MS_CAM_S32 MS_CAM_ISP_SetExposureAttr(MS_CAM_ISP_EXPOSURE_ATTR_S *sExpAttr)
{
	MS_CAM_ISP_EXPOSURE_ATTR_S strPrevSetting;
	bool bExpTbl, bShutter, bMaxGain, bMinGain, bAperture;

#define CHANGED(m) (memcmp(&sExpAttr->m, &strPrevSetting.m, sizeof(sExpAttr->m)) != 0)
	if (!AE_OK())
		return -1;

	memset(&strPrevSetting, 0, sizeof(strPrevSetting));
	MS_CAM_ISP_GetExposureAttr(&strPrevSetting);

	if (CHANGED(eState))
		MS_CAM_SetSMState(sExpAttr->eState);
	if (CHANGED(sAuto.sConvSpeed))
		MS_CAM_SetConvergeSpeed(&sExpAttr->sAuto.sConvSpeed);
	if (CHANGED(sAuto.sConvThd))
		MS_CAM_SetConvergeThd(&sExpAttr->sAuto.sConvThd);
	if (CHANGED(sAuto.sAeTarget))
		MS_CAM_SetAETarget(&sExpAttr->sAuto.sAeTarget);
	if (CHANGED(sAuto.eFlicker))
		MS_CAM_SetFlicker(sExpAttr->sAuto.eFlicker);
	if (CHANGED(sAuto.sWinWeight)) {
		if (CHANGED(sAuto.sWinWeight.nWghtTbl))
			MS_CAM_SetAEWinWgt(&sExpAttr->sAuto.sWinWeight);
		else
			MS_CAM_SetAEWinWgtType((MS_CAM_AE_WIN_WGT_TYPE *)&sExpAttr->sAuto.sWinWeight.eID);
	}
	if (CHANGED(sAuto.sAEStragety))
		MS_CAM_SetAEStrategy(&sExpAttr->sAuto.sAEStragety);
	if (CHANGED(sAuto.u4SlowShutterLVx10Thd))
		AE_CALL(SetLongShutterLVx10Thd, sExpAttr->sAuto.u4SlowShutterLVx10Thd);

	bExpTbl = (bool)CHANGED(sAuto.sExpTable);
	bShutter = (bool)CHANGED(sAuto.sMinMaxShutter);
	bMaxGain = (bool)CHANGED(sAuto.sMaxGain);
	bMinGain = (bool)CHANGED(sAuto.sMinGain);
	bAperture = (bool)CHANGED(sAuto.sMinMaxAperture);
	if (bShutter || bMaxGain || bMinGain || bAperture) {
		MS_CAM_SetPlainExpTbl(&sExpAttr->sAuto.sExpTable);
		MS_CAM_SetMinMaxShutterUS(&sExpAttr->sAuto.sMinMaxShutter);
		MS_CAM_SetMaxGains(&sExpAttr->sAuto.sMaxGain);
		MS_CAM_SetMinGains(&sExpAttr->sAuto.sMinGain);
		MS_CAM_SetMinMaxAperture(&sExpAttr->sAuto.sMinMaxAperture);
	} else if (bExpTbl) {
		MS_CAM_SetPlainExpTbl(&sExpAttr->sAuto.sExpTable);
	}

	if (sExpAttr->eMode == MS_ISP_AUTO_MODE) {
		if (CHANGED(eMode))
			MS_CAM_SetAEMode(&sExpAttr->eMode);
		return 0;
	}

	if (CHANGED(sManual.sExpGain) || strCameraInfo.pAeHandle->strManualExp.i4SSVxBASE == 0)
		MS_CAM_SetManualExpoWGain(&sExpAttr->sManual.sExpGain);
	if (CHANGED(sManual.ePriorityType)) {
		switch (sExpAttr->sManual.ePriorityType) {
		case MS_AE_MODE_AV:
			AE_CALL(SetExpMode, AE_MODE_AV);
			break;
		case MS_AE_MODE_SV:
			AE_CALL(SetExpMode, AE_MODE_SV);
			break;
		case MS_AE_MODE_TV:
			AE_CALL(SetExpMode, AE_MODE_TV);
			break;
		case MS_AE_MODE_M:
			AE_CALL(SetExpMode, AE_MODE_M);
			break;
		default:
			break;
		}
	}
#undef CHANGED
	return 0;
}

MS_CAM_S32 MS_CAM_ISP_GetExposureAttr(MS_CAM_ISP_EXPOSURE_ATTR_S *sExpAttr)
{
	AE_EXP_MODE eAE_MODE;

	if (!AE_OK())
		return -1;

	switch (AE_CALL(GetSMState)) {
	case AE_SM_START:
	case AE_SM_CAL:
	case AE_SM_RESUME:
		sExpAttr->eState = MS_ISP_STATE_NORMAL;
		break;
	case AE_SM_PAUSE:
	case AE_SM_STOP:
	case AE_SM_EXIT:
		sExpAttr->eState = MS_ISP_STATE_PAUSE;
		break;
	}
	MS_CAM_GetAEMode(&sExpAttr->eMode);
	AE_CALL(GetExpMode, &eAE_MODE);
	switch (eAE_MODE) {
	case AE_MODE_A:
		sExpAttr->sManual.ePriorityType = MS_AE_MODE_A;
		break;
	case AE_MODE_AV:
		sExpAttr->sManual.ePriorityType = MS_AE_MODE_AV;
		break;
	case AE_MODE_SV:
		sExpAttr->sManual.ePriorityType = MS_AE_MODE_SV;
		break;
	case AE_MODE_TV:
		sExpAttr->sManual.ePriorityType = MS_AE_MODE_TV;
		break;
	case AE_MODE_M:
		sExpAttr->sManual.ePriorityType = MS_AE_MODE_M;
		break;
	}
	AE_CALL(GetLongShutterLVx10Thd, &sExpAttr->sAuto.u4SlowShutterLVx10Thd);
	MS_CAM_GetManualExpoWGain(&sExpAttr->sManual.sExpGain);
	MS_CAM_GetConvergeSpeed(&sExpAttr->sAuto.sConvSpeed);
	MS_CAM_GetConvergeThd(&sExpAttr->sAuto.sConvThd);
	MS_CAM_GetAETarget(&sExpAttr->sAuto.sAeTarget);
	MS_CAM_GetFlicker(&sExpAttr->sAuto.eFlicker);
	MS_CAM_GetAEWinWgt(&sExpAttr->sAuto.sWinWeight);
	MS_CAM_GetPlainExpTbl(&sExpAttr->sAuto.sExpTable);
	MS_CAM_GetMinMaxShutterUS(&sExpAttr->sAuto.sMinMaxShutter);
	MS_CAM_GetMinMaxAperture(&sExpAttr->sAuto.sMinMaxAperture);
	MS_CAM_GetMaxGains(&sExpAttr->sAuto.sMaxGain);
	MS_CAM_GetMinGains(&sExpAttr->sAuto.sMinGain);
	MS_CAM_GetAEStrategy(&sExpAttr->sAuto.sAEStragety);
	return 0;
}

MS_CAM_S32 MS_CAM_ISP_GetAEHWStats(void *pBuffer, MS_CAM_U32 u4BuffSize)
{
	MS_CAM_AE_STATIS *pStatis = NULL;
	ISP_AEAWB_WIN win;

	if (!HANDLE_OK(strCameraInfo.pIspHalHandle, "ISP HAL"))
		return -1;
	if (u4BuffSize < sizeof(MS_CAM_AE_STATIS)) {
		ISP_ERR("[%s] Size of buffer %d is less than %d (ISP_AE_STATIS)\n", __FUNCTION__, u4BuffSize,
			(int)sizeof(MS_CAM_AE_STATIS));
		return -1;
	}
	strCameraInfo.pIspHalHandle->pHal_AE_GetStatsAddr(strCameraInfo.pIspHalHandle, (ISP_AE_AVGS **)&pStatis);
	memset(pBuffer, 0, u4BuffSize);
	AlgoMgr_GetAEWin(&win);
	pthread_mutex_lock(&strCameraInfo.pIspHalHandle->MutexAEStatsDone);
	memcpy(pBuffer, pStatis, win.u2BlkNum_x * win.u2BlkNum_y * sizeof(ISP_AE_AVGS));
	pthread_mutex_unlock(&strCameraInfo.pIspHalHandle->MutexAEStatsDone);
	return 0;
}

MS_CAM_S32 MS_CAM_ISP_SetRGBIRExposureAttr(MS_CAM_ISP_RGBIR_EXPOSURE_ATTR_S *sRGBIRExpAttr)
{
	cam_ae_handle_t *ae = strCameraInfo.pAeHandle;

	if (!AE_OK())
		return -1;
	ae->i4_K1_Of_IR_Index_x10000 = sRGBIRExpAttr->i4K1OfIRIndex_x10000;
	ae->u2TotalMaxLimit = sRGBIRExpAttr->u2RGBIRMaxLimit;
	ae->u2TotalMaxLimitBackup = sRGBIRExpAttr->u2RGBIRMaxLimit;
	ae->u2IRMaxLimit = sRGBIRExpAttr->u2IRMaxLimit;
	ae->u2IRMaxLimitBackup = sRGBIRExpAttr->u2IRMaxLimit;
	ae->u2IRFeedBakckRatioMinLimit = sRGBIRExpAttr->u2FeedBackRatioMinLimit;
	ae->bForceReCal = TRUE;
	return 0;
}

MS_CAM_S32 MS_CAM_ISP_GetRGBIRExposureAttr(MS_CAM_ISP_RGBIR_EXPOSURE_ATTR_S *sRGBIRExpAttr)
{
	cam_ae_handle_t *ae = strCameraInfo.pAeHandle;

	if (!AE_OK())
		return -1;
	sRGBIRExpAttr->i4K1OfIRIndex_x10000 = ae->i4_K1_Of_IR_Index_x10000;
	sRGBIRExpAttr->u2RGBIRMaxLimit = ae->u2TotalMaxLimit;
	sRGBIRExpAttr->u2IRMaxLimit = ae->u2IRMaxLimit;
	sRGBIRExpAttr->u2FeedBackRatioMinLimit = ae->u2IRFeedBakckRatioMinLimit;
	return 0;
}

MS_CAM_S32 MS_CAM_ISP_QueryExposureInfo(MS_ISP_EXP_INFO_S *sExpInfo)
{
	if (!AE_OK())
		return -1;
	sExpInfo->bIsStable = (MS_CAM_BOOL)AE_CALL(isStable);
	sExpInfo->bIsReachBoundary = (MS_CAM_BOOL)AE_CALL(isReachBoundary);
	AE_CALL(GetCurExpoWGain, &sExpInfo->sExpValue.u4FNx10, &sExpInfo->sExpValue.u4SensorGain,
		&sExpInfo->sExpValue.u4ISPGain, &sExpInfo->sExpValue.u4US);
	MS_CAM_GetAEHistWghtY(&sExpInfo->sHist_Wght_Y);
	sExpInfo->u4LVx10 = AE_CALL(GetCurLV);
	sExpInfo->u4BV_Value = AE_CALL(GetCurBV);
	sExpInfo->u4SceneTarget = strCameraInfo.pAeHandle->u4SceneTarget;
	return 0;
}

MS_CAM_S32 MS_CAM_ISP_SetExposureStgyProp(u32 u4Strength, u32 u4Sensitivity)
{
	if (!AE_OK())
		return -1;
	AE_CALL(SetAEStrategyProp, u4Strength, u4Sensitivity);
	return 0;
}

MS_CAM_S32 MS_CAM_ISP_GetExposureStgyProp(u32 *u4Strength, u32 *u4Sensitivity)
{
	if (!AE_OK())
		return -1;
	AE_CALL(GetAEStrategyProp, u4Strength, u4Sensitivity);
	return 0;
}

MS_CAM_S32 MS_CAM_SetAEWindowBlockNumber(MS_CAM_AE_WIN_BLOCK_NUM eBlkNum)
{
	static const u16 blocks[][2] = {
		[MS_AE_16x24] = { 16, 24 },
		[MS_AE_32x24] = { 32, 24 },
		[MS_AE_64x48] = { 64, 48 },
		[MS_AE_64x45] = { 64, 45 },
		[MS_AE_128x80] = { 128, 80 },
		[MS_AE_128x90] = { 128, 90 },
	};
	ISP_AEAWB_WIN win;

	if (!HANDLE_OK(strCameraInfo.pIspHalHandle, "ISP HAL") || !HANDLE_OK(strCameraInfo.pIspHandle, "ISP"))
		return -1;
	win.u2BlkNum_x = blocks[eBlkNum][0];
	win.u2BlkNum_y = blocks[eBlkNum][1];
	win.u2BlkSize_x = strCameraInfo.pIspHandle->ImgRect.width / win.u2BlkNum_x;
	win.u2BlkSize_y = strCameraInfo.pIspHandle->ImgRect.height / win.u2BlkNum_y;
	strCameraInfo.pIspHalHandle->pHal_AE_SetWin(strCameraInfo.pIspHalHandle, win);
	return 0;
}

MS_CAM_S32 MS_CAM_SetHistogramWindow(const MS_CAM_HIST_WIN *HistWin, int WinIdx)
{
	ISP_HISTO_WIN wnd;

	if (!HANDLE_OK(strCameraInfo.pIspHalHandle, "ISP HAL"))
		return -1;
	wnd.u2Stawin_x_offset = HistWin->u2Stawin_x_offset;
	wnd.u2Stawin_x_size = HistWin->u2Stawin_x_size;
	wnd.u2Stawin_y_offset = HistWin->u2Stawin_y_offset;
	wnd.u2Stawin_y_size = HistWin->u2Stawin_y_size;
	strCameraInfo.pIspHalHandle->pHal_HISTO_SetWins(strCameraInfo.pIspHalHandle, &wnd, WinIdx);
	return 0;
}

MS_CAM_S32 MS_CAM_SetExposure(MS_CAM_EXPOSURECONTROLTYPE *ExposureType)
{
	AE_SCENE scene;

	if (!AE_OK())
		return -1;
	switch (ExposureType->eExposureControl) {
	case MS_ExposureControlAuto:
		scene = AE_SCENE_AUTO;
		break;
	case MS_ExposureControlNight:
		scene = AE_SCENE_NIGHT;
		break;
	case MS_ExposureControlBackLight:
		scene = AE_SCENE_BACKLIGHT;
		break;
	case MS_ExposureControlSpotLight:
		scene = AE_SCENE_SPOTLIGHT;
		break;
	case MS_ExposureControlSports:
		scene = AE_SCENE_SPORTS;
		break;
	case MS_ExposureControlBeach:
		scene = AE_SCENE_BEACH;
		break;
	case MS_ExposureControlLargeAperture:
		scene = AE_SCENE_LARGE_APERTURE;
		break;
	case MS_ExposureControlSmallApperture:
		scene = AE_SCENE_SMALL_APERTURE;
		break;
	default:
		scene = AE_SCENE_NONE;
		break;
	}
	return AE_CALL(SetScene, scene);
}

MS_CAM_S32 MS_CAM_GetExposure(MS_CAM_EXPOSURECONTROLTYPE *ExposureType)
{
	AE_SCENE scene = AE_SCENE_NONE;

	if (!AE_OK())
		return -1;
	AE_CALL(GetScene, &scene);
	switch ((unsigned int)scene) {
	case AE_SCENE_NONE:
	case MS_ExposureControlKhronosExtensions:
		ExposureType->eExposureControl = MS_ExposureControlOff;
		return 0;
	case AE_SCENE_AUTO:
		ExposureType->eExposureControl = MS_ExposureControlAuto;
		return 0;
	case AE_SCENE_NIGHT:
		ExposureType->eExposureControl = MS_ExposureControlNight;
		return 0;
	case AE_SCENE_BACKLIGHT:
		ExposureType->eExposureControl = MS_ExposureControlBackLight;
		return 0;
	case AE_SCENE_SPOTLIGHT:
		ExposureType->eExposureControl = MS_ExposureControlSpotLight;
		return 0;
	case AE_SCENE_SPORTS:
		ExposureType->eExposureControl = MS_ExposureControlSports;
		return 0;
	case AE_SCENE_BEACH:
		ExposureType->eExposureControl = MS_ExposureControlBeach;
		return 0;
	case AE_SCENE_LARGE_APERTURE:
		ExposureType->eExposureControl = MS_ExposureControlLargeAperture;
		return 0;
	case AE_SCENE_SMALL_APERTURE:
		ExposureType->eExposureControl = MS_ExposureControlSmallApperture;
		return 0;
	default:
		return -1;
	}
}

MS_CAM_S32 MS_CAM_SetExposureValue(MS_CAM_EXPOSUREVALUETYPE *ExposureValue)
{
	if (!AE_OK())
		return -1;
	AE_CALL(SetManualExpo, ExposureValue->nApertureFNumber, ExposureValue->nSensitivity,
		ExposureValue->nShutterSpeedUsec);
	return 0;
}

MS_CAM_S32 MS_CAM_ISP_WaitFrameSync(MS_CAM_U32 timeout)
{
	if (!HANDLE_OK(strCameraInfo.pIspHalHandle, "ISP HAL"))
		return -1;
	return strCameraInfo.pIspHalHandle->pHal_WaitVEndSR(strCameraInfo.pIspHalHandle, timeout) ? -1 : 0;
}
