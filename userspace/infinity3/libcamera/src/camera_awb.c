#include "camera_priv.h"

extern DBG_ITEM Dbg_Items[DBG_TAG_MAX];

#define AWB_OK() HANDLE_OK(strCameraInfo.pAwbHandle, "AWB")
#define AWB_CALL(func, ...) strCameraInfo.pAwbHandle->pAWB_##func(strCameraInfo.pAwbHandle, ##__VA_ARGS__)

#define WP_WEIGHT_MAX 400
#define AWB_STATS_BLOCKS (128 * 90)

MS_CAM_S32 MS_CAM_ISP_SetWBAttr(MS_CAM_ISP_WB_ATTR_S *sWBAttr)
{
	MS_CAM_ISP_AWB_ATTR *at;
	MWB_ATTR_S sMwbAttr;
	AWB_CALIB_GLOBAL_S sCalibGlobal;
	AWB_CT_LIMIT_ATTR_S sCTLimit;
	int ret;
	int i;

	if (!AWB_OK())
		return -1;
	at = &sWBAttr->sAuto;

	AWB_CALL(SetApiState, (AWB_API_STATE)sWBAttr->eState);
	AWB_CALL(SetApiMode, (AWB_API_MODE)sWBAttr->eMode);
	AWB_CALL(SetConvergeSpeed, at->u2Speed);

	sMwbAttr.u2Rgain = sWBAttr->sManual.u2Rgain;
	sMwbAttr.u2Grgain = sWBAttr->sManual.u2Grgain;
	sMwbAttr.u2Gbgain = sWBAttr->sManual.u2Gbgain;
	sMwbAttr.u2Bgain = sWBAttr->sManual.u2Bgain;
	ret = AWB_CALL(SetMwbAttr, &sMwbAttr);

	AWB_CALL(SetAwbAlgType, at->eAlgType);
	AWB_CALL(SetConvergeThd, at->uTolerance);
	AWB_CALL(SetGainStrength, at->uRGStrength, at->uBGStrength);
	AWB_CALL(SetOpMode, at->u2ZoneSel == 0 ? AWB_OP_SUM : AWB_OP_NORMAL);

	sCalibGlobal.u2RefColorTemp = at->u2RefColorTemp;
	sCalibGlobal.Rgain = at->u2RefRgain;
	sCalibGlobal.Bgain = at->u2RefBgain;
	AWB_CALL(SetCalibGlobalAttr, sCalibGlobal);
	AWB_CALL(SetCtHighLow, at->u2HighColorTemp, at->u2LowColorTemp);

	sCTLimit.bEnable = (bool)at->sCTLimit.bEnable;
	sCTLimit.eOpType = (AWB_CT_LIMIT_TYPE)at->sCTLimit.eOpType;
	sCTLimit.u2HighRgLimit = at->sCTLimit.u2HighRgLimit;
	sCTLimit.u2HighBgLimit = at->sCTLimit.u2HighBgLimit;
	sCTLimit.u2LowRgLimit = at->sCTLimit.u2LowRgLimit;
	sCTLimit.u2LowBgLimit = at->sCTLimit.u2LowBgLimit;
	AWB_CALL(SetCtLimit, sCTLimit);

	for (i = 0; i < AWB_LV_CT_TBL_NUM; i++) {
		AWB_CALL(SetLvColorTempWeight, i, at->u2LvWeight[i].pWeight);
		AWB_CALL(SetPreferRRatio, i, at->u2PreferRRatio[i].pRatio);
		AWB_CALL(SetPreferBRatio, i, at->u2PreferBRatio[i].pRatio);
	}

	strCameraInfo.pAwbHandle->bWpWeightEnable = (bool)at->bWpWeightEnable;
	for (i = 0; i < AWB_CT_TBL_NUM; i++) {
		if (at->u2WpWeight[i] == 0)
			at->u2WpWeight[i] = 1;
		else if (at->u2WpWeight[i] > WP_WEIGHT_MAX)
			at->u2WpWeight[i] = WP_WEIGHT_MAX;
	}
	AWB_CALL(SetWpWeight, at->u2WpWeight);

	return ret ? -1 : 0;
}

MS_CAM_S32 MS_CAM_ISP_GetWBAttr(MS_CAM_ISP_WB_ATTR_S *sWBAttr)
{
	MS_CAM_ISP_AWB_ATTR *at;
	AWB_API_STATE eState;
	AWB_API_MODE eMode;
	MWB_ATTR_S sMwbAttr;
	AWB_CALIB_GLOBAL_S sCalibGlobal;
	AWB_CT_LIMIT_ATTR_S sCTLimit;
	u16 u2AwbAlgType;
	u16 u2OpeMode;
	int i;

	if (!AWB_OK())
		return -1;
	at = &sWBAttr->sAuto;

	AWB_CALL(GetApiState, &eState);
	sWBAttr->eState = (MS_CAM_ISP_SM_STATE)eState;
	AWB_CALL(GetApiMode, &eMode);
	sWBAttr->eMode = (MS_CAM_ISP_OP_MODE)eMode;
	AWB_CALL(GetConvergeSpeed, &at->u2Speed);

	AWB_CALL(GetMwbAttr, &sMwbAttr);
	sWBAttr->sManual.u2Rgain = sMwbAttr.u2Rgain;
	sWBAttr->sManual.u2Grgain = sMwbAttr.u2Grgain;
	sWBAttr->sManual.u2Gbgain = sMwbAttr.u2Gbgain;
	sWBAttr->sManual.u2Bgain = sMwbAttr.u2Bgain;

	AWB_CALL(GetAwbAlgType, &u2AwbAlgType);
	at->eAlgType = (MS_CAM_AWB_ALG_TYPE)u2AwbAlgType;
	AWB_CALL(GetConvergeThd, &at->uTolerance);
	AWB_CALL(GetGainStrength, &at->uRGStrength, &at->uBGStrength);
	AWB_CALL(GetOpMode, &u2OpeMode);
	at->u2ZoneSel = u2OpeMode != AWB_OP_SUM;

	AWB_CALL(GetCalibGlobalAttr, &sCalibGlobal);
	at->u2RefColorTemp = sCalibGlobal.u2RefColorTemp;
	at->u2RefRgain = sCalibGlobal.Rgain;
	at->u2RefBgain = sCalibGlobal.Bgain;
	AWB_CALL(GetCtHighLow, &at->u2HighColorTemp, &at->u2LowColorTemp);

	AWB_CALL(GetCtLimit, &sCTLimit);
	at->sCTLimit.bEnable = (MS_CAM_BOOL)sCTLimit.bEnable;
	at->sCTLimit.eOpType = (MS_CAM_ISP_OP_MODE)sCTLimit.eOpType;
	at->sCTLimit.u2HighRgLimit = sCTLimit.u2HighRgLimit;
	at->sCTLimit.u2HighBgLimit = sCTLimit.u2HighBgLimit;
	at->sCTLimit.u2LowRgLimit = sCTLimit.u2LowRgLimit;
	at->sCTLimit.u2LowBgLimit = sCTLimit.u2LowBgLimit;

	for (i = 0; i < AWB_LV_CT_TBL_NUM; i++) {
		AWB_CALL(GetLvColorTempWeight, i, at->u2LvWeight[i].pWeight);
		AWB_CALL(GetPreferRRatio, i, at->u2PreferRRatio[i].pRatio);
		AWB_CALL(GetPreferBRatio, i, at->u2PreferBRatio[i].pRatio);
	}

	at->bWpWeightEnable = (MS_CAM_BOOL)strCameraInfo.pAwbHandle->bWpWeightEnable;
	AWB_CALL(GetWpWeight, at->u2WpWeight);
	return 0;
}

MS_CAM_S32 MS_CAM_ISP_SetWBAttrEx(MS_CAM_ISP_AWB_ATTR_EX_S *sWBAttrEx)
{
	AWB_EXTRA_LT_S sExtraLT;
	int i;

	if (!AWB_OK())
		return -1;
	AWB_CALL(SetLightAreaScale, sWBAttrEx->uAreaScale);
	sExtraLT.bEnable = (bool)sWBAttrEx->bExtraLightEn;
	for (i = 0; i < 4; i++) {
		sExtraLT.pUserArea[i].u2WhiteRgain = sWBAttrEx->sLightInfo[i].u2WhiteRgain;
		sExtraLT.pUserArea[i].u2WhiteBgain = sWBAttrEx->sLightInfo[i].u2WhiteBgain;
		sExtraLT.pUserArea[i].uAreaSize = sWBAttrEx->sLightInfo[i].uAreaSize;
		sExtraLT.pUserArea[i].bExclude = (bool)sWBAttrEx->sLightInfo[i].bExclude;
	}
	AWB_CALL(SetUserExtraArea, sExtraLT);
	return 0;
}

MS_CAM_S32 MS_CAM_ISP_GetWBAttrEx(MS_CAM_ISP_AWB_ATTR_EX_S *sWBAttrEx)
{
	AWB_EXTRA_LT_S sExtraLT;
	int i;

	if (!AWB_OK())
		return -1;
	AWB_CALL(GetLightAreaScale, &sWBAttrEx->uAreaScale);
	AWB_CALL(GetUserExtraArea, &sExtraLT);
	sWBAttrEx->bExtraLightEn = (MS_CAM_BOOL)sExtraLT.bEnable;
	for (i = 0; i < 4; i++) {
		sWBAttrEx->sLightInfo[i].u2WhiteRgain = sExtraLT.pUserArea[i].u2WhiteRgain;
		sWBAttrEx->sLightInfo[i].u2WhiteBgain = sExtraLT.pUserArea[i].u2WhiteBgain;
		sWBAttrEx->sLightInfo[i].uAreaSize = sExtraLT.pUserArea[i].uAreaSize;
		sWBAttrEx->sLightInfo[i].bExclude = (MS_CAM_BOOL)sExtraLT.pUserArea[i].bExclude;
	}
	return 0;
}

MS_CAM_S32 MS_CAM_ISP_QueryWBInfo(MS_CAM_ISP_AWB_INFO_S *sWBInfo)
{
	AWB_ISP_GAIN sAwbGain;

	if (!AWB_OK())
		return -1;
	AWB_CALL(GetColorTemp, &sWBInfo->u2ColorTemp);
	AWB_CALL(GetWBIspGain, &sAwbGain);
	sWBInfo->u2Rgain = sAwbGain.Rgain;
	sWBInfo->u2Grgain = sAwbGain.Grgain;
	sWBInfo->u2Gbgain = sAwbGain.Gbgain;
	sWBInfo->u2Bgain = sAwbGain.Bgain;
	return 0;
}

MS_CAM_S32 MS_CAM_ISP_SetWBCTCaliAttr(MS_CAM_AWB_CT_CALI_ATTR *sCtAttr)
{
	AWB_CT_CALIB_S sCtCalibParam;

	if (!AWB_OK())
		return -1;
	sCtCalibParam.u2StartIdx = sCtAttr->u2StartIdx;
	sCtCalibParam.u2EndIdx = sCtAttr->u2EndIdx;
	memcpy(sCtCalibParam.u2CtParams, sCtAttr->u2CtParams, sizeof(sCtCalibParam.u2CtParams));
	return AWB_CALL(SetCTCalibParam, &sCtCalibParam);
}

MS_CAM_S32 MS_CAM_ISP_GetWBCTCaliAttr(MS_CAM_AWB_CT_CALI_ATTR *sCtAttr)
{
	AWB_CT_CALIB_S sCtCalibParam;
	int ret;

	if (!AWB_OK())
		return -1;
	ret = AWB_CALL(GetCTCalibParam, &sCtCalibParam);
	sCtAttr->u2StartIdx = sCtCalibParam.u2StartIdx;
	sCtAttr->u2EndIdx = sCtCalibParam.u2EndIdx;
	memcpy(sCtAttr->u2CtParams, sCtCalibParam.u2CtParams, sizeof(sCtAttr->u2CtParams));
	return ret;
}

MS_CAM_S32 MS_CAM_ISP_SetWBCTWeight(MS_CAM_U16 u2LvIndex, MS_CAM_AWB_CT_WEIGHT *sCtWeight)
{
	if (!AWB_OK())
		return -1;
	if (sCtWeight == NULL) {
		ISP_ERR("[%s] address is empty\n", __FUNCTION__);
		return -1;
	}
	if (u2LvIndex >= AWB_LV_CT_TBL_NUM) {
		ISP_ERR("[%s] LvIndex=%d error\n", __FUNCTION__, u2LvIndex);
		return -1;
	}
	return AWB_CALL(SetLvColorTempWeight, u2LvIndex, sCtWeight->pWeight);
}

MS_CAM_S32 MS_CAM_ISP_GetWBCTWeight(MS_CAM_U16 u2LvIndex, MS_CAM_AWB_CT_WEIGHT *sCtWeight)
{
	if (!AWB_OK())
		return -1;
	if (sCtWeight == NULL) {
		ISP_ERR("[%s] address is empty\n", __FUNCTION__);
		return -1;
	}
	if (u2LvIndex >= AWB_LV_CT_TBL_NUM) {
		ISP_ERR("[%s] LvIndex=%d error\n", __FUNCTION__, u2LvIndex);
		return -1;
	}
	return AWB_CALL(GetLvColorTempWeight, u2LvIndex, sCtWeight->pWeight);
}

MS_CAM_S32 MS_CAM_ISP_GetAWBHWStats(void *pBuffer, MS_CAM_U32 u4BuffSize)
{
	if (!HANDLE_OK(strCameraInfo.pIspHalHandle, "ISP HAL"))
		return -1;
	if (u4BuffSize != AWB_STATS_BLOCKS * 3) {
		ISP_ERR("[%s] Size of buffer error, size need %d\n", __FUNCTION__, AWB_STATS_BLOCKS * 3);
		return -1;
	}
	strCameraInfo.pIspHalHandle->pHal_AWB_GetStats(strCameraInfo.pIspHalHandle, pBuffer, AWB_STATS_BLOCKS);
	return 0;
}

MS_CAM_S32 MS_CAM_ISP_GetAWBCTStats(MS_CAM_AWB_CT_STATISTICS *pCtStatis)
{
	if (!AWB_OK())
		return -1;
	if (pCtStatis == NULL) {
		ISP_ERR("[%s] buffer is empty\n", __FUNCTION__);
		return -1;
	}
	AWB_CALL(GetCTStatistics, &pCtStatis->u2Width, &pCtStatis->u2Height, pCtStatis->pStatisX, pCtStatis->pStatisY);
	return 0;
}

MS_CAM_S32 MS_CAM_SetWhiteBalance(MS_CAM_WHITEBALCONTROLTYPE *WBType)
{
	u16 AWBMode;

	if (!AWB_OK())
		return -1;
	switch (WBType->eWhiteBalControl) {
	case MS_AWB_CONTROL_OFF:
		AWBMode = 0;
		break;
	case MS_AWB_CONTROL_AUTO:
		AWBMode = 1;
		break;
	case MS_AWB_CONTROL_SUNLIGHT:
		AWBMode = 2;
		break;
	case MS_AWB_CONTROL_CLOUDY:
		AWBMode = 3;
		break;
	case MS_AWB_CONTROL_SHADE:
		AWBMode = 4;
		break;
	case MS_AWB_CONTROL_TUNGSTEN:
		AWBMode = 5;
		break;
	case MS_AWB_CONTROL_FLUORESCENT:
		AWBMode = 6;
		break;
	case MS_AWB_CONTROL_INCANDESCENT:
		AWBMode = 7;
		break;
	case MS_AWB_CONTROL_FLASH:
		AWBMode = 8;
		break;
	case MS_AWB_CONTROL_HORIZON:
		AWBMode = 9;
		break;
	default:
		return -1;
	}
	cfg_setcfgbyenum(DBG_AWB_MODE_CONTROL, &AWBMode);
	return AWB_CALL(SetDebugInfoByItem, strCameraInfo.pDbgBuf + Dbg_Items[DBG_AWB_MODE_CONTROL].uBufferOffset,
			DBG_AWB_MODE_CONTROL);
}

MS_CAM_S32 MS_CAM_GetWhiteBalance(MS_CAM_WHITEBALCONTROLTYPE *WBType)
{
	static const MS_WHITEBALCONTROLTYPE control[] = {
		MS_AWB_CONTROL_OFF,
		MS_AWB_CONTROL_AUTO,
		MS_AWB_CONTROL_SUNLIGHT,
		MS_AWB_CONTROL_CLOUDY,
		MS_AWB_CONTROL_SHADE,
		MS_AWB_CONTROL_TUNGSTEN,
		MS_AWB_CONTROL_FLUORESCENT,
		MS_AWB_CONTROL_INCANDESCENT,
		MS_AWB_CONTROL_FLASH,
		MS_AWB_CONTROL_HORIZON,
	};
	u16 AWBMode = -1;

	if (!AWB_OK())
		return -1;
	AWB_CALL(GetDebugInfoByItem, strCameraInfo.pDbgBuf, DBG_AWB_MODE_CONTROL);
	cfg_getcfgbyenum(DBG_AWB_MODE_CONTROL, &AWBMode);
	if (AWBMode < ARRAY_SIZE(control))
		WBType->eWhiteBalControl = control[AWBMode];
	return 0;
}

MS_CAM_S32 MS_CAM_SetAwbAttr(MS_CAM_AWB_ATTR *AwbType)
{
	if (!AWB_OK())
		return -1;
	AWB_CALL(SetAwbAttr, (AWB_ATTR_S *)AwbType);
	return 0;
}

MS_CAM_S32 MS_CAM_GetAwbAttr(MS_CAM_AWB_ATTR *AwbType)
{
	if (!AWB_OK())
		return -1;
	AWB_CALL(GetAwbAttr, (AWB_ATTR_S *)AwbType);
	return 0;
}

MS_CAM_S32 MS_CAM_SetMwbAttr(MS_CAM_MWB_ATTR *MwbType)
{
	if (!AWB_OK())
		return -1;
	AWB_CALL(SetMwbAttr, (MWB_ATTR_S *)MwbType);
	return 0;
}

MS_CAM_S32 MS_CAM_GetMwbAttr(MS_CAM_MWB_ATTR *MwbType)
{
	if (!AWB_OK())
		return -1;
	AWB_CALL(GetMwbAttr, (MWB_ATTR_S *)MwbType);
	return 0;
}

MS_CAM_S32 MS_CAM_SetAwbSampling(MS_CAM_U32 SizeX, MS_CAM_U32 SizeY)
{
	ISP_AWB_WIN win;

	if (!HANDLE_OK(strCameraInfo.pIspHalHandle, "ISP HAL") || !HANDLE_OK(strCameraInfo.pIspHandle, "ISP"))
		return -1;
	win.u2BlkNum_x = 128;
	win.u2BlkNum_y = 90;
	win.u2BlkVaild_x = SizeX;
	win.u2BlkVaild_y = SizeY;
	if (win.u2BlkVaild_x > (int)strCameraInfo.pIspHandle->ImgRect.width / 128 ||
	    win.u2BlkVaild_y > (int)strCameraInfo.pIspHandle->ImgRect.height / 90 ||
	    win.u2BlkVaild_x < 4 || win.u2BlkVaild_y < 2) {
		puts("Awb win over range!!");
		return -1;
	}
	strCameraInfo.pIspHalHandle->pHal_AWB_SetWin(strCameraInfo.pIspHalHandle, win);
	return 0;
}
